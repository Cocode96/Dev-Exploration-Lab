// 모듈 파일 두 개를 바꾸지 않고 다른 프로그램에 붙이는 가장 작은 예제다.
#include "Experiment.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
int main()
{
    try
    {
        const auto file = std::filesystem::temp_directory_path() / "input-replay-attach.txt";
        const auto recording = Experiment::record(42);
        std::ofstream(file, std::ios::binary) << Experiment::encode(recording);
        std::ifstream in(file, std::ios::binary);
        auto loaded = Experiment::decode({std::istreambuf_iterator<char>(in), {}});
        in.close();
        std::filesystem::remove(file);
        const auto original = Experiment::replay(recording, 120);
        const int same =
            Experiment::first_difference(original, Experiment::replay(loaded, 30));
        loaded.inputs[100].fire = !loaded.inputs[100].fire;
        const int changed =
            Experiment::first_difference(original, Experiment::replay(loaded, 30));
        const int reused = Experiment::first_difference(
            original, Experiment::replay(recording, 30, true));
        std::cout << "file replay difference=" << same << ", changed tick=" << changed
                  << ", reused input difference=" << reused << '\n';
        const bool passed = same == -1 && changed == 100 && reused >= 0;
        std::cout << (passed ? "ATTACH PASS\n" : "ATTACH FAIL\n");
        return passed ? 0 : 1;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
