#pragma once
#include <cstdint>
#include <string>
bool JaguarCDBoot(const std::string&,uint32_t&);
void JaguarCDClose();
void JaguarCDMix(int& left,int& right);
