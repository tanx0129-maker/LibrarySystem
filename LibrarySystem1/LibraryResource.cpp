// ============================================================
// LibraryResource.cpp —— 基类里与“副本数量”有关的实现
// 借出、归还、改数量都在这里统一做边界检查，
// 派生类不需要（也不应该）自己再算一遍库存。
// ============================================================
#define _CRT_SECURE_NO_WARNINGS

#include "LibraryResource.h"

#include <algorithm>

// 初始化列表按成员声明顺序完成赋值。
// std::max(1, totalCopies)：即使调用方传 0 或负数，也至少保证 1 本，
// 避免出现“总数是 0 却能借”的非法状态。
LibraryResource::LibraryResource(const std::string& id,
    const std::string& title,
    int totalCopies)
    : id(id),
    title(title),
    totalCopies(std::max(1, totalCopies)),
    availableCopies(std::max(1, totalCopies)) {
}

const std::string& LibraryResource::getId() const {
    return id;
}

const std::string& LibraryResource::getTitle() const {
    return title;
}

int LibraryResource::getTotalCopies() const {
    return totalCopies;
}

int LibraryResource::getAvailableCopies() const {
    return availableCopies;
}

// 只要还有一本在库就能借。
// 这只是“查状态”，不修改任何数据。
bool LibraryResource::isAvailable() const {
    return availableCopies > 0;
}

// 派生类 update() 修改标题的唯一入口：空标题直接拒绝，
// 避免把“没有名字的资源”写进容器或文件。
bool LibraryResource::setTitle(const std::string& newTitle) {
    if (newTitle.empty()) {
        return false;
    }

    title = newTitle;
    return true;
}

// 借出一本：先判断、再修改，失败返回 false。
// 调用方 LibrarySystem::borrowBook 会根据返回值决定要不要写借阅记录。
bool LibraryResource::borrowCopy() {
    if (availableCopies <= 0) {
        return false;
    }

    --availableCopies;
    return true;
}

// 归还一本：可借数已经等于总数，说明数据不一致或重复归还，
// 直接拒绝，防止可借数超过库存。
bool LibraryResource::returnCopy() {
    if (availableCopies >= totalCopies) {
        return false;
    }

    ++availableCopies;
    return true;
}

// 修改总数量。难点是要同时维护两个数的关系：
// 已借出 = 总数 - 可借数，这个差值不能因为改总数而丢失。
// 所以先算出已借出数量，新总数不能小于它，否则可借数会变成负数。
bool LibraryResource::changeQuantity(int quantity) {
    const int borrowedCopies = totalCopies - availableCopies;
    if (quantity < 1 || quantity < borrowedCopies) {
        return false;
    }

    totalCopies = quantity;
    availableCopies = totalCopies - borrowedCopies;
    return true;
}

// 读文件时恢复“总数 + 可借数”。
// 旧数据里可能把数字写坏，这里做完整范围校验，而不是悄悄夹取，
// 这样 loadBooks() 能发现文件损坏并返回 false。
bool LibraryResource::restoreInventory(int newTotalCopies,
    int newAvailableCopies) {
    if (newTotalCopies < 1 ||
        newAvailableCopies < 0 ||
        newAvailableCopies > newTotalCopies) {
        return false;
    }

    totalCopies = newTotalCopies;
    availableCopies = newAvailableCopies;
    return true;
}

// 公共字段的有效性检查；派生类重写时先调用它，再补自己的字段。
bool LibraryResource::isValid() const {
    return !id.empty() &&
        !title.empty() &&
        totalCopies >= 1 &&
        availableCopies >= 0 &&
        availableCopies <= totalCopies;
}
