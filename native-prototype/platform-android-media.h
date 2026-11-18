#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include <cstdint>
#ifdef __ANDROID__
int tankticsAndroidMovieBegin(const std::filesystem::path&,int,bool);
int tankticsAndroidMovieStatus(int);
std::string tankticsAndroidMovieError(int);
void tankticsAndroidMovieEnd(int);
std::vector<uint32_t> tankticsAndroidMovieThumbnail(const std::filesystem::path&);
#endif
