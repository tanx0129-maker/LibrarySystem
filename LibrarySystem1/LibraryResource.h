// ============================================================
// LibraryResource.h —— 图书馆资源的抽象基类
// 三种资源（图书 / 杂志 / 电子资源）共有“编号、标题、总副本数、
// 可借副本数”，以及“借出 / 归还 / 改数量”这些统一行为，都放在这里；
// 各自不同的显示、存盘、修改细节，用纯虚函数留给派生类实现。
//
// 本版把数据成员全部改为 private，库存只能通过 friend 的
// LibrarySystem 调用受控接口修改，外部拿不到可写入口。
// ============================================================
#pragma once

#include <string>
#include <utility>

class LibrarySystem;

class LibraryResource {
private:
    std::string id;
    std::string title;
    int totalCopies;
    int availableCopies;

protected:
    // 构造函数放在 protected：外部不能造基类对象，派生类构造时却能调用它，
    // 完成 id / title / 副本数这部分“共有部分”的初始化。
    LibraryResource(const std::string& id,
        const std::string& title,
        int totalCopies = 1);

    // 只允许派生类在 update() 里改标题；空标题会被拒绝。
    bool setTitle(const std::string& title);

    // 库存修改只对 LibrarySystem 开放：
    //   borrowCopy / returnCopy   借出、归还一本
    //   changeQuantity            调整总数量（不能小于已借出数）
    //   restoreInventory          从文件恢复“总数 + 可借数”（会校验范围）
    // 这样 main 即使拿到 shared_ptr<LibraryResource> 也改不了库存。
    bool borrowCopy();
    bool returnCopy();
    bool changeQuantity(int quantity);
    bool restoreInventory(int totalCopies, int availableCopies);

    friend class LibrarySystem;

public:
    // 虚析构函数：程序用基类指针（shared_ptr<LibraryResource>）管理派生对象，
    // 析构必须是 virtual，否则释放时只调基类析构，派生类那部分不会释放。
    virtual ~LibraryResource() = default;

    // 一组只读访问器。返回 const 引用是为了避免字符串拷贝；
    // 末尾的 const 表示这个函数不修改对象，const 对象也能调用。
    const std::string& getId() const;
    const std::string& getTitle() const;
    int getTotalCopies() const;
    int getAvailableCopies() const;
    bool isAvailable() const;

    // 四个“对象自身行为”的纯虚函数：
    // 显示、存盘、修改都由具体资源决定。
    virtual std::string getType() const = 0;
    virtual std::string displayInfo() const = 0;
    virtual std::string serialize() const = 0;
    virtual bool update(const std::string& title,
        const std::string& creator,
        const std::string& detail) = 0;

    // 借阅规则也交给具体资源决定，而不是在 LibrarySystem 里
    // 按类型写 if/else。新增资源类型时只需要实现这两个函数。
    virtual int getLoanPeriodDays() const = 0;
    virtual double getDailyFine() const = 0;

    // 界面提示用的两个专有字段名（如“作者/出版社”），
    // 让 main 不再根据类型字符串决定提示什么。
    virtual std::pair<std::string, std::string> getDetailLabels() const = 0;

    // 由具体资源检查自己的字段是否完整；
    // addResource() 和 loadBooks() 都会调用，避免把坏数据放进容器。
    virtual bool isValid() const;
};
