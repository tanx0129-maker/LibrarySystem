// ============================================================
// Teacher.h —— 教师用户，继承自 User
// 教师的借期在资源基准上再加 30 天。
// ============================================================
#pragma once

#include "User.h"

class Teacher : public User {
public:
    Teacher(const std::string& id,
        const std::string& name,
        const std::string& department,
        int maxBorrowCount);

    std::string getRole() const override;
    int getLoanPeriodBonus() const override;
};
