using System.Diagnostics;
using System.Net.WebSockets;
using System.Text;
using System.Text.Json;
using System.Threading.Channels;
using System.Runtime.InteropServices;

if (args.Length == 2 && args[0] == "--replay")
{
    using var trace = JsonDocument.Parse(File.ReadAllText(args[1]));
    var player = new Player(0);
    foreach (var step in trace.RootElement.EnumerateArray())
    {
        int[]? values = null;
        var input = step.GetProperty("input");
        try
        {
            if (input.ValueKind == JsonValueKind.Array && input.GetArrayLength() == 6)
            {
                var list = new List<int>();
                foreach (var v in input.EnumerateArray())
                {
                    if (!v.TryGetInt32(out int n) || Math.Abs((long)n)>1000000) { list.Clear(); break; }
                    list.Add(n);
                }
                if (list.Count==6) values=list.ToArray();
            }
        }
        catch (InvalidOperationException) { }
        Console.WriteLine(Convert.ToBase64String(player.Handle(values, step.GetProperty("now").GetDouble())));
    }
    return;
}

if (OperatingSystem.IsWindows() && NativeTimer.timeBeginPeriod(1) != 0)
    throw new InvalidOperationException("timeBeginPeriod(1) failed");
var builder = WebApplication.CreateBuilder(args);
builder.Logging.ClearProviders();
builder.WebHost.UseUrls("http://127.0.0.1:8765");
var app = builder.Build();
app.UseWebSockets(new WebSocketOptions { KeepAliveInterval = Timeout.InfiniteTimeSpan });
var world = new World();
app.MapGet("/metrics", () => { lock (world.Gate) return Results.Json(new Dictionary<string, double>(world.Metrics)); });
app.MapGet("/ticks", () => { lock (world.Gate) return Results.Json(world.TickSamples.ToArray()); });
app.MapGet("/clock", () => Results.Json(World.Now / 1000));
app.Map("/ws", async context =>
{
    if (!context.WebSockets.IsWebSocketRequest ||
        !int.TryParse(context.Request.Query["pid"], out int pid) ||
        !int.TryParse(context.Request.Query["room"], out int room))
    { context.Response.StatusCode = 400; return; }
    using var ws = await context.WebSockets.AcceptWebSocketAsync();
    using var stop = CancellationTokenSource.CreateLinkedTokenSource(context.RequestAborted);
    bool game = context.Request.Query["scenario"] == "game";
    var client = new Client(new Player(pid), ws, stop);
    lock (world.Gate)
    {
        world.Metrics["connections"]++;
        if (game)
        {
            if (!world.Rooms.ContainsKey(room)) world.Rooms[room] = new();
            world.Rooms[room][pid] = client;
        }
    }
    async Task Writer()
    {
        await foreach (var data in client.Queue.Reader.ReadAllAsync(stop.Token))
        {
            await ws.SendAsync(data, WebSocketMessageType.Binary, true, stop.Token);
            lock (world.Gate) world.Metrics["tx_bytes"] += data.Length;
        }
    }
    async Task Reader()
    {
        byte[] data = new byte[129];
        while (!stop.IsCancellationRequested)
        {
            int count = 0;
            WebSocketReceiveResult result;
            do
            {
                result = await ws.ReceiveAsync(new ArraySegment<byte>(data, count, data.Length-count), stop.Token);
                if (result.MessageType == WebSocketMessageType.Close) return;
                count += result.Count;
                if (count > 128) return;
            } while (!result.EndOfMessage);
            int[]? values = null;
            try
            {
                if (count == 128 && result.MessageType == WebSocketMessageType.Binary)
                {
                    using var doc = JsonDocument.Parse(data.AsMemory(0, count));
                    if (doc.RootElement.ValueKind == JsonValueKind.Array && doc.RootElement.GetArrayLength() == 6)
                    {
                        var list = new List<int>();
                        foreach (var item in doc.RootElement.EnumerateArray())
                        {
                            if (!item.TryGetInt32(out int n) || Math.Abs((long)n) > 1000000) { list.Clear(); break; }
                            list.Add(n);
                        }
                        if (list.Count == 6) values = list.ToArray();
                    }
                }
            }
            catch (Exception ex) when (ex is JsonException or InvalidOperationException or FormatException) { }
            lock (world.Gate)
            {
                world.Metrics["inputs"]++;
                world.Metrics["rx_bytes"] += count;
                world.Enqueue(client, client.Player.Handle(values, World.Now), "ack_enqueued");
            }
        }
    }
    Task writer = Writer(), reader = Reader();
    try { await Task.WhenAny(writer, reader); }
    finally
    {
        stop.Cancel();
        try { await Task.WhenAll(writer, reader); } catch (Exception) { }
        lock (world.Gate)
        {
            if (game && world.Rooms.TryGetValue(room, out var players))
            {
                players.Remove(pid);
                if (players.Count == 0) world.Rooms.Remove(room);
            }
        }
        if (ws.State == WebSocketState.CloseReceived)
            try { await ws.CloseOutputAsync(WebSocketCloseStatus.NormalClosure, "", CancellationToken.None); } catch (WebSocketException) { }
    }
});
var ticking = world.Tick(app.Lifetime.ApplicationStopping);
await app.RunAsync();
try { await ticking; } catch (OperationCanceledException) { }
if (OperatingSystem.IsWindows()) NativeTimer.timeEndPeriod(1);

static class NativeTimer
{
    [DllImport("winmm.dll")] public static extern uint timeBeginPeriod(uint period);
    [DllImport("winmm.dll")] public static extern uint timeEndPeriod(uint period);
}

class Client(Player player, WebSocket socket, CancellationTokenSource stop)
{
    public Player Player = player;
    public WebSocket Socket = socket;
    public CancellationTokenSource Stop = stop;
    public Channel<byte[]> Queue = Channel.CreateBounded<byte[]>(new BoundedChannelOptions(256)
    { FullMode = BoundedChannelFullMode.Wait, SingleReader = true });
}

class World
{
    public readonly object Gate = new();
    public Dictionary<int, Dictionary<int, Client>> Rooms = new();
    public List<double[]> TickSamples = new();
    public Dictionary<string, double> Metrics = new()
    {
        ["inputs"]=0,["ack_enqueued"]=0,["snapshot_enqueued"]=0,["queue_overflow"]=0,
        ["rx_bytes"]=0,["tx_bytes"]=0,["ticks"]=0,["skipped_ticks"]=0,
        ["tick_lag_sum_ms"]=0,["tick_lag_max_ms"]=0,["connections"]=0
    };
    public static double Now => Stopwatch.GetTimestamp() * 1000.0 / Stopwatch.Frequency;
    public static byte[] Pack(object value, int size)
    {
        byte[] bytes = JsonSerializer.SerializeToUtf8Bytes(value);
        if (bytes.Length > size) throw new InvalidOperationException("wire envelope overflow");
        byte[] result = new byte[size];
        Array.Fill(result, (byte)' ');
        bytes.CopyTo(result, 0);
        return result;
    }
    public void Enqueue(Client c, byte[] data, string kind)
    {
        if (c.Queue.Writer.TryWrite(data)) Metrics[kind]++;
        else { Metrics["queue_overflow"]++; c.Stop.Cancel(); }
    }
    public async Task Tick(CancellationToken stop)
    {
        double due = Now + 100;
        int tick = 0;
        while (!stop.IsCancellationRequested)
        {
            await Task.Delay(TimeSpan.FromMilliseconds(Math.Max(0.1, due - Now)), stop);
            if (Now < due) continue;
            lock (Gate)
            {
                double now = Now, lag = Math.Max(0, now - due);
                int skipped = (int)(lag / 100);
                tick += skipped + 1;
                due += (skipped + 1) * 100;
                Metrics["ticks"]++; Metrics["skipped_ticks"] += skipped;
                Metrics["tick_lag_sum_ms"] += lag;
                Metrics["tick_lag_max_ms"] = Math.Max(Metrics["tick_lag_max_ms"], lag);
                TickSamples.Add([now / 1000, lag, skipped]);
                foreach (var (rid, room) in Rooms)
                {
                    var players = room.Values.OrderBy(c => c.Player.Pid).ToArray();
                    foreach (var c in players) c.Player.Advance(now);
                    byte[] payload = Pack(new object[] { "state", tick, rid, players.Select(c => c.Player.Row()).ToArray(), (long)(now * 1000) }, 128 + 64 * players.Length);
                    foreach (var c in players) Enqueue(c, payload, "snapshot_enqueued");
                }
            }
        }
    }
}

class Player(int pid)
{
    public int Pid = pid;
    int x, y, seq, phase, fid, catches;
    double started;
    readonly Dictionary<int, byte[]> cache = new();
    readonly Queue<int> cacheOrder = new();
    public int[] Row() => [Pid, x, y, phase, fid, catches];
    public void Advance(double now)
    {
        if (phase is 1 or 2)
        {
            double age = now - started;
            phase = age > 1000 ? 4 : age >= 500 ? 2 : 1;
        }
    }
    public byte[] Handle(int[]? v, double now)
    {
        if (v is null) return World.Pack(new object[] { "ack", -1, 1, x, y, phase, fid, catches }, 128);
        int s=v[0], op=v[1], dx=v[2], dy=v[3], dt=v[4], f=v[5];
        if (cache.TryGetValue(s, out var cached)) return cached;
        Advance(now);
        int code=0;
        if (s <= seq) code=2;
        else
        {
            seq=s;
            switch (op)
            {
                case 0: break;
                case 1:
                    if (dt < 1 || dt > 200 || (long)dx*dx+(long)dy*dy > (long)(5*dt)*(5*dt)) code=3;
                    else if (Math.Abs(x+dx)>10000 || Math.Abs(y+dy)>10000) code=4;
                    else { x+=dx; y+=dy; }
                    break;
                case 2:
                    if (f<=fid) code=5;
                    else if (phase is 1 or 2) code=6;
                    else { fid=f; started=now; phase=1; }
                    break;
                case 3:
                    if (f!=fid || phase is not (1 or 2)) code=5;
                    else if (phase==1) { phase=4; code=7; }
                    else { phase=3; catches++; }
                    break;
                default: code=8; break;
            }
        }
        byte[] response=World.Pack(new object[] { "ack", s, code, x, y, phase, fid, catches }, 128);
        cache[s]=response; cacheOrder.Enqueue(s);
        if (cacheOrder.Count>128) cache.Remove(cacheOrder.Dequeue());
        return response;
    }
}
