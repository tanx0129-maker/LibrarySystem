// ============================================================
// User.h —— 用户基类（抽象类）
// 学生和教师共有的信息（编号、姓名、院系、最大借阅数）放在这里；
// 身份和借期加成由纯虚函数交给派生类决定。
//
// 本版把字段改为 private，修改只能走带校验的 set 接口；
// 构造函数设为 protected，User 本身不能被实例化。
// ============================================================
#pragma once

#include <string>

class User {
private:
    std::string id;
    std::string name;
    std::string department;
    int maxBorrowCount;

protected:
    User(const std::string& id,
        const std::string& name,
        const std::string& department,
        int maxBorrowCount);

public:
    // 有虚函数的基类，析构函数必须 virtual。
    virtual ~User() = default;

    // 身份由派生类决定：Student / Teacher。
    virtual std::string getRole() const = 0;

    // 教师借期比资源基准多 30 天，学生不加。
    // 这个规则也通过虚函数表达，LibrarySystem 不再按角色写 if/else。
    virtual int getLoanPeriodBonus() const = 0;

    // 只读访问器，返回 const 引用，避免拷贝。
    const std::string& getId() const;
    const std::string& getName() const;
    const std::string& getDepartment() const;
    int getMaxBorrowCount() const;

    // 统一的用户信息展示；内部调用虚函数 getRole()/getLoanPeriodBonus()。
    std::string displayInfo() const;

    // 修改接口：空姓名、空院系、非正上限都会被拒绝，返回 false。
    bool setName(const std::string& name);
    bool setDepartment(const std::string& department);
    bool setMaxBorrowCount(int maxBorrowCount);

    // 借阅上限的合法范围：1～100 本。
    static bool isValidMaxBorrowCount(int value);
};
