// ============================================================
// User.cpp —— 用户基类的实现
// ============================================================
#define _CRT_SECURE_NO_WARNINGS
#include "User.h"

#include <algorithm>
#include <sstream>

namespace {
    const int kMinBorrowCount = 1;
    const int kMaxBorrowCount = 100;
}

// 构造函数把上限收进合法区间，保证任何 User 对象一创建就满足不变量。
// 业务层 addUser()/loadUsers() 仍会先校验，非法输入不会走到这里。
User::User(const std::string& id,
    const std::string& name,
    const std::string& department,
    int maxBorrowCount)
    : id(id),
    name(name),
    department(department),
    maxBorrowCount(std::max(kMinBorrowCount,
        std::min(maxBorrowCount, kMaxBorrowCount))) {
}

const std::string& User::getId() const {
    return id;
}

const std::string& User::getName() const {
    return name;
}

const std::string& User::getDepartment() const {
    return department;
}

int User::getMaxBorrowCount() const {
    return maxBorrowCount;
}

// 展示格式统一放在基类，角色和借期加成由虚函数提供。
// 以后增加研究生、校外读者等角色时，这里一行都不用改。
std::string User::displayInfo() const {
    std::ostringstream output;
    output << getRole() << " | " << id << " | " << name
        << " | " << department
        << " | 最大借阅：" << maxBorrowCount;

    if (getLoanPeriodBonus() > 0) {
        output << " | 借期加成：" << getLoanPeriodBonus() << " 天";
    }

    return output.str();
}

bool User::setName(const std::string& newName) {
    if (newName.empty()) {
        return false;
    }

    name = newName;
    return true;
}

bool User::setDepartment(const std::string& newDepartment) {
    if (newDepartment.empty()) {
        return false;
    }

    department = newDepartment;
    return true;
}

// 借阅上限必须大于 0，否则“最多借 0 本”会让用户永远借不了书；
// 上限过大也没有实际意义，这里限制在 1～100。
bool User::setMaxBorrowCount(int newMaxBorrowCount) {
    if (!isValidMaxBorrowCount(newMaxBorrowCount)) {
        return false;
    }

    maxBorrowCount = newMaxBorrowCount;
    return true;
}

bool User::isValidMaxBorrowCount(int value) {
    return value >= kMinBorrowCount && value <= kMaxBorrowCount;
}
