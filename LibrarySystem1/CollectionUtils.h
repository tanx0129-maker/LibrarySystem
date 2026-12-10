// ============================================================
// CollectionUtils.h —— 一个很小的函数模板
// 模板的作用是“类型参数化”：countItems 不关心 vector 里装的是资源、
// 用户还是别的类型，编译时会为实际用到的类型各生成一份代码。
// ============================================================
#pragma once

#include <cstddef>
#include <vector>

template <typename T>
// typename T 是类型参数；只要传入 vector<T>，就能算出元素个数。
// 这里虽然只是调用 size()，但写成模板后，
// 容器换了元素类型，函数也不用重写。
std::size_t countItems(const std::vector<T>& items) {
    return items.size();
}
