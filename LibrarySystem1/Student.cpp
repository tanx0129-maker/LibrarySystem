#define _CRT_SECURE_NO_WARNINGS
#include "Student.h"

Student::Student(const std::string& id,
    const std::string& name,
    const std::string& department,
    int maxBorrowCount)
    : User(id, name, department, maxBorrowCount) {
}

// 返回身份字符串。保存用户时，它就是 users.txt 第一段的类型标签。
std::string Student::getRole() const {
    return "Student";
}

// 学生按资源的基准借期借阅，没有额外加成。
int Student::getLoanPeriodBonus() const {
    return 0;
}
