"""Loopback-only review UI; no external assets, microphone or activity collection."""
import json
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import secrets
from urllib.parse import urlsplit
from context_store import Store


def make_server(home, port):
    token = secrets.token_urlsafe(32)
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *args):
            pass

        def reply(self, code, body, content_type='application/json; charset=utf-8'):
            data = body.encode('utf-8') if isinstance(body,str) else json.dumps(body,ensure_ascii=False).encode('utf-8')
            self.send_response(code)
            self.send_header('Content-Type',content_type)
            self.send_header('Content-Length',str(len(data)))
            self.send_header('Cache-Control','no-store')
            self.send_header('X-Content-Type-Options','nosniff')
            self.send_header('Content-Security-Policy',"default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'")
            self.end_headers(); self.wfile.write(data)

        def host_ok(self):
            return self.headers.get('Host') == f'127.0.0.1:{self.server.server_port}'

        def do_GET(self):
            if not self.host_ok(): return self.reply(403,{'error':'Invalid host'})
            if self.path=='/':
                page=Path(__file__).with_name('index.html').read_text(encoding='utf-8').replace('__TOKEN__',token)
                return self.reply(200,page,'text/html; charset=utf-8')
            if self.headers.get('X-Context-Token')!=token: return self.reply(403,{'error':'Missing token'})
            if self.path=='/api/state':
                store=Store(home)
                try: return self.reply(200,store.snapshot())
                finally: store.close()
            return self.reply(404,{'error':'Not found'})

        def do_POST(self):
            origin=f'http://127.0.0.1:{self.server.server_port}'
            if (not self.host_ok() or self.headers.get('X-Context-Token')!=token
                or self.headers.get('Origin')!=origin or self.headers.get('Content-Type')!='application/json'):
                return self.reply(403,{'error':'Same-origin request required'})
            try:
                size=int(self.headers.get('Content-Length','0'))
                if not 0<size<=8192: raise ValueError('Invalid request size')
                data=json.loads(self.rfile.read(size).decode('utf-8'))
                if not isinstance(data,dict): raise ValueError('Object required')
            except (ValueError,UnicodeError): return self.reply(400,{'error':'Invalid JSON body'})
            store=Store(home)
            try:
                if self.path=='/api/record':
                    store.update(data['id'],data['revision'],data.get('statement'),data.get('state'))
                elif self.path=='/api/enabled': store.set_enabled(data['enabled'])
                elif self.path=='/api/search':
                    if not isinstance(data.get('query'),str) or len(data['query'])>1000: raise ValueError('Query too long')
                    context,ids=store.pack(data['query'],data.get('cwd',''))
                    return self.reply(200,{'context':context,'record_ids':ids})
                else: return self.reply(404,{'error':'Not found'})
                return self.reply(200,{'ok':True})
            except (KeyError,ValueError,TypeError) as e: return self.reply(409,{'error':str(e)})
            finally: store.close()
    return ThreadingHTTPServer(('127.0.0.1',port),Handler)


def serve(home,port):
    server=make_server(home,port)
    print(f'Personal Work Context: http://127.0.0.1:{server.server_port}',flush=True)
    try: server.serve_forever()
    finally: server.server_close()
