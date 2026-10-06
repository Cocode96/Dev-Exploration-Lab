#include "ExerciseRunner.h"
#include <iostream>
#include <stdexcept>
using namespace std;
using namespace Engine;

int main(int argc, char **argv)
{
    try
    {
        if (argc != 2)
            return 1;
        ExerciseRunner runner;
        runner.initialize(filesystem::path(argv[1]));
        vector<array<float, 6>> inputs(128 * 72, {.2f, .8f, .25f, .7f, .5f, .5f});
        auto run = [&](int room, const string &source, bool expected, const char *label) {
            if (!runner.start(room, source, inputs))
                throw runtime_error("Could not start exercise");
            while (runner.running())
            {
                runner.poll();
                Sleep(20);
            }
            if (!runner.finished() || runner.passed() != expected)
            {
                cerr << runner.report();
                throw runtime_error(label);
            }
            if (runner.load_code(room) != source)
                throw runtime_error("Draft not preserved");
            cout << "PASS " << label << '\n';
        };
        // Reference implementations belong to tests only; starter return holes stay empty.
        run(0,
            "float bilinear(float a,float b,float c,float d,float x,float y){return "
            "(a*(1-x)+b*x)*(1-y)+(c*(1-x)+d*x)*y;}",
            true, "bilinear success");
        run(1, "float blend_history(float a,float b,float w){return a+(b-a)*w;}", true, "history success");
        run(2, "float previous_x(float x,float movement){return x-movement;}", true, "reprojection success");
        run(2, "float previous_x(float x,float movement){return x+movement;}", false, "wrong sign rejected");
        if (runner.output().size() != 128 * 72)
            throw runtime_error("Wrong answer should still have a preview");
        run(1, "float blend_history(float a,float b,float w){return ;}", false, "compiler error rejected");
        if (!runner.output().empty())
            throw runtime_error("Stale preview after compiler error");
        run(1, "float blend_history(float a,float b,float w){volatile int n=0; for(;;){n=1;} }", false,
            "runtime timeout");
        if (runner.report().find("5 seconds") == string::npos)
            throw runtime_error("Timeout not reported");
        if (!runner.start(0, runner.load_code(0), inputs))
            throw runtime_error("Cancel start");
        runner.cancel();
        if (runner.running())
            throw runtime_error("Cancel failed");
        cout << "PASS job cancellation and draft persistence\n";
    }
    catch (const exception &error)
    {
        cerr << error.what() << '\n';
        return 1;
    }
}
