#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace std;
#include "student.cpp"

float evaluate(const array<float, 6>& args)
{
#if LESSON == 0
    return bilinear(args[0], args[1], args[2], args[3], args[4], args[5]);
#elif LESSON == 1
    return blend_history(args[0], args[1], args[2]);
#else
    return previous_x(args[0], args[1]);
#endif
}

int main()
{
    try
    {
        vector<array<float, 6>> data(128 * 72);
        ifstream input("input.bin", ios::binary);
        input.read(reinterpret_cast<char*>(data.data()), static_cast<streamsize>(data.size() * sizeof(data[0])));
        if (!input || input.peek() != EOF) throw runtime_error("Invalid input file");
        vector<float> output;
        for (const auto& args : data)
        {
            const float value = evaluate(args);
            if (!isfinite(value)) throw runtime_error("Non-finite output");
            output.push_back(value);
        }
        ofstream image("output.bin", ios::binary);
        image.write(reinterpret_cast<const char*>(output.data()), static_cast<streamsize>(output.size() * sizeof(float)));
        if (!image) throw runtime_error("Cannot write output");
        image.close();
#if LESSON == 0
        const vector<array<float, 6>> cases = {{0,1,1,0,.5f,.5f}, {0,.2f,.8f,1,.25f,.75f},
            {.2f,.6f,.4f,1,0,0}, {.2f,.6f,.4f,1,1,0}, {.2f,.6f,.4f,1,0,1},
            {.2f,.6f,.4f,1,1,1}, {1,0,0,1,.2f,.3f}, {-1,1,-1,1,.5f,.7f}};
        const vector<float> expected = {.5f,.65f,.2f,.6f,.4f,1,.62f,0};
#elif LESSON == 1
        const vector<array<float, 6>> cases = {{.2f,.8f,.25f}, {.2f,.8f,0}, {.2f,.8f,1},
            {0,1,.5f}, {1,0,.2f}, {-2,2,.25f}, {.7f,.7f,.4f}};
        const vector<float> expected = {.35f,.2f,.8f,.5f,.8f,-1,.7f};
#else
        const vector<array<float, 6>> cases = {{42,2}, {10,-3}, {.5f,.25f}, {0,8}, {112,12}, {-5,-4}, {20,0}};
        const vector<float> expected = {40,13,.25f,-8,100,-1,20};
#endif
        cout << setprecision(numeric_limits<float>::max_digits10);
        bool passed = true;
        for (size_t index = 0; index < cases.size(); ++index)
        {
            const float actual = evaluate(cases[index]);
            const bool ok = isfinite(actual) && abs(actual - expected[index]) < .00001f;
            cout << (ok ? "PASS" : "FAIL") << " case " << index + 1 << " input [";
            for (float value : cases[index]) cout << value << ' ';
            cout << "] expected " << expected[index] << ", actual " << actual << '\n';
            passed &= ok;
        }
        cout << (passed ? "ALL TESTS PASSED" : "CHECK THE FAILED CASES") << '\n';
        return passed ? 0 : 2;
    }
    catch (const exception& error) { cerr << "ERROR: " << error.what() << '\n'; return 3; }
}
