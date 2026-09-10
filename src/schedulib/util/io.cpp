#include <schedulib/util/io.hpp>

#include <schedulib/util/macros.hpp>

namespace sl
{
	
	auto FileExtension::extension(const std::filesystem::path& path) -> std::expected<FileType, Error> {
		auto it = s_formatter_map.find(path.extension().string());
		SL_SOFT_ASSERT(it != s_formatter_map.end(), ErrorCode::INVALID_FILE_EXTENSION, "extension not supported: '{}'", path.extension().string());
		return it->second;
	}
	
} // namespace sl
