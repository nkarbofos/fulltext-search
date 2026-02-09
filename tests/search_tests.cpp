#include <gtest/gtest.h>
#include <string>
#include <memory>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <array>

std::string exec(std::string command) {
    const char* cmd = command.c_str();
    std::array<char, 128> buffer;
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd, "r"), pclose);
    if (!pipe) {
        throw std::runtime_error("popen() failed!");
    }
    while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe.get()) != nullptr) {
        result += buffer.data();
    }
    return result;
}

TEST(ZeroArg, test1) {
    std::string command = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/lib/FilesFind)";
    std::string result = exec(command);
    std::string correct = "R(Error: Expected word or '(')";
    ASSERT_EQ(result, correct);
}

TEST(OneArg, test1) {
    std::string command = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/lib/FilesFind 'aaa')";
    std::string result = exec(command);
    std::string correct = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t1/f1\naaa 2\naaa 3\naaa 4\n/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t2/f3\naaa 6)";
    ASSERT_EQ(result, correct);
}

TEST(OneArg, test2) {
    std::string command = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/lib/FilesFind '(aaa)')";
    std::string result = exec(command);
    std::string correct = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t1/f1\naaa 2\naaa 3\naaa 4\n/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t2/f3\naaa 6)";
    ASSERT_EQ(result, correct);
}

TEST(TwoArg, test1) {
    std::string command = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/lib/FilesFind 'aaa OR bbb')";
    std::string result = exec(command);
    std::string correct = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t2/f2\nbbb 2\n/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t1/f1\naaa 2\naaa 3\naaa 4\n/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t2/f3\naaa 6)";
    ASSERT_EQ(result, correct);
}

TEST(TwoArg, test2) {
    std::string command = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/lib/FilesFind 'Aaa OR BBb')";
    std::string result = exec(command);
    std::string correct = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t2/f2\nbbb 2\n/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t1/f1\naaa 2\naaa 3\naaa 4\n/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t2/f3\naaa 6)";
    ASSERT_EQ(result, correct);
}

TEST(TwoArg, test3) {
    std::string command = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/lib/FilesFind '(Aaa OR BBb)')";
    std::string result = exec(command);
    std::string correct = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t2/f2\nbbb 2\n/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t1/f1\naaa 2\naaa 3\naaa 4\n/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t2/f3\naaa 6)";
    ASSERT_EQ(result, correct);
}

TEST(ThreeArg, test1) {
    std::string command = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/lib/FilesFind '(aaa OR bbb) AND ccc')";
    std::string result = exec(command);
    std::string correct = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t2/f3\naaa 6\nccc 2\nccc 5)";
    ASSERT_EQ(result, correct);
}

TEST(ThreeArg, test2) {
    std::string command = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/lib/FilesFind 'aaa OR (bbb AND ccc)')";
    std::string result = exec(command);
    std::string correct = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t2/f3\naaa 6\nccc 2\nccc 5\n/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t1/f1\naaa 2\naaa 3\naaa 4)";
    ASSERT_EQ(result, correct);
}

TEST(ThreeArg, test3) {
    std::string command = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/lib/FilesFind 'aaa OR bbb AND ccc')";
    std::string result = exec(command);
    std::string correct = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t2/f3\naaa 6\nccc 2\nccc 5\n/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t1/f1\naaa 2\naaa 3\naaa 4)";
    ASSERT_EQ(result, correct);
}

TEST(ThreeArg, test4) {
    std::string command = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/lib/FilesFind '(aaa OR bbb AND ccc)')";
    std::string result = exec(command);
    std::string correct = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t2/f3\naaa 6\nccc 2\nccc 5\n/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t1/f1\naaa 2\naaa 3\naaa 4)";
    ASSERT_EQ(result, correct);
}

TEST(ThreeArg, test5) {
    std::string command = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/lib/FilesFind '(aaa OR (bbb) AND ccc)')";
    std::string result = exec(command);
    std::string correct = "R(/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t2/f3\naaa 6\nccc 2\nccc 5\n/home/nikita/ITMO/Sem2/Bases_prog/labwork11-nkarbofos/TestDir/t1/f1\naaa 2\naaa 3\naaa 4)";
    ASSERT_EQ(result, correct);
}