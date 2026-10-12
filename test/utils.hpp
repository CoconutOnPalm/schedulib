#pragma once

#include <filesystem>

const std::filesystem::path samples_dir = std::filesystem::path{__FILE__}.parent_path() / "samples";

inline std::string load_file(const std::filesystem::path& path) {
	std::ifstream ifstr(path);
	std::stringstream buffer;
	buffer << ifstr.rdbuf();
	return buffer.str();
}

inline void trim(std::string& s) {
	auto not_space = [](unsigned char c){ return !std::isspace(c); };	
	s.erase(std::ranges::find_if(s | std::views::reverse, not_space).base(), s.end());	
	s.erase(s.begin(), std::ranges::find_if(s, not_space));
}
