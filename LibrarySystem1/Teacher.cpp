#define _CRT_SECURE_NO_WARNINGS

#include "Teacher.h"

Teacher::Teacher(const std::string& id,
    const std::string& name,
    const std::string& department,
    int maxBorrowCount)
    : User(id, name, department, maxBorrowCount) {
}

// 返回身份字符串，写入 users.txt 的第一段。
std::string Teacher::getRole() const {
    return "Teacher";
}

// 教师借期在资源基准上再加 30 天。
int Teacher::getLoanPeriodBonus() const {
    return 30;
}
