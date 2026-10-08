private:

    static consteval std::span<const char* const> getPreferredExtensionsInternal() {
            std::vector<std::meta::info> members = std::meta::static_data_members_of(^^VmaExtensions, std::meta::access_context::unchecked());

            std::vector<const char*> extNames;
            extNames.reserve(members.size());

            for (const std::meta::info& member : members) {
                if (!std::meta::is_class_member(member)) {
                   continue;
                }

                extNames.emplace_back(
                    std::meta::extract<VmaExtensions::Extension>(member).name
                );
            }

            return std::define_static_array(extNames); 
    }
public:

    static constexpr std::vector<std::string_view> getPreferredExtensions() {
        static constexpr std::span<const char* const> rawPtrNames = getPreferredExtensionsInternal();
        std::vector<std::string_view> names = {};
        names.reserve(rawPtrNames.size());

        template for(constexpr const char* str : rawPtrNames) {
            names.emplace_back(str);
        }

        return names;
    }
