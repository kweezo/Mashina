#include "core/op_manager/op.hpp"

namespace mash::vk {
    Op::Op(std::span<ResourceDependency> resources, std::span<ResHandle> dependencies):
     dependencies(std::from_range, dependencies), resources(), rwField()  {

        for (const ResourceDependency& resource : resources) {
            this->resources.emplace_back(resource.handle);
            rwField.emplace_back(resource.write);
        }
    }
}