#pragma once
#include <iostream>
#include <stdexcept>
#include <string>

#define TEST_CASE(name) static void name(); int main_##name = (name(), 0); static void name()
#define REQUIRE(cond) do { if(!(cond)) throw std::runtime_error(std::string("REQUIRE failed: ")+ #cond); } while(0)

inline int run_all_tests(){ return 0; }
