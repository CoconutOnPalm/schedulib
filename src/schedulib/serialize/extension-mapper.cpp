#include <schedulib/serialize/extension-mapper.hpp>

#include <schedulib/util/macros.hpp>

namespace sl
{
	
	auto ExtensionMapper::extension(const std::filesystem::path& path) -> std::expected<FileType, Error> {
		auto it = s_formatter_map.find(path.extension().string());
		SL_SOFT_ASSERT(it != s_formatter_map.end(), ErrorCode::INVALID_FILE_EXTENSION, "extension not supported: '{}'", path.extension().string());
		return it->second;
	}

    std::shared_ptr<SerializerBase> ExtensionMapper::serializer(const std::filesystem::path& path)
    {
		auto file_type = extension(path);
		if (!file_type.has_value()) {
			return nullptr;
		}

		auto it = s_serializer_map.find(file_type.value());
		if (it == s_serializer_map.end()) {
			return nullptr;
		}

		return it->second;
    }

} // namespace sl
