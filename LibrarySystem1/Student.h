// ============================================================
// Student.h —— 学生用户，继承自 User
// 学生没有借期加成；身份由 getRole() 返回。
// ============================================================
#pragma once

#include "User.h"

class Student : public User {
public:
    Student(const std::string& id,
        const std::string& name,
        const std::string& department,
        int maxBorrowCount);

    std::string getRole() const override;
    int getLoanPeriodBonus() const override;
};
