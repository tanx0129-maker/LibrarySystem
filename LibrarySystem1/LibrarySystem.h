// ============================================================
// LibrarySystem.h —— 系统的“业务核心”
// 它把三类数据（资源、用户、借阅记录）组合在一起，
// 对外只暴露“能做什么”（借书、还书、存盘……），
// 把“怎么存、怎么找”藏成私有成员。这是系统层面的封装。
//
// 本版对外只返回 const 视图，外部拿到的是
// shared_ptr<const LibraryResource> / const User*，无法绕过业务层改数据。
// ============================================================
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Book.h"
#include "BorrowRecord.h"
#include "LibraryResource.h"
#include "User.h"

class LibrarySystem {
private:
    // 组合关系：图书馆统一管理不同派生类型的资源对象。
    // 资源容器存的是基类指针，三种资源对象都能放进来；
    // 用 shared_ptr 而不是裸指针，容器清空时对象会自动释放。
    // 下面的用户容器同理：学生和教师都是 User 的派生类。
    std::vector<std::shared_ptr<LibraryResource>> resources;
    std::vector<std::shared_ptr<User>> users;
    // 借阅记录用“对象”而不是指针：记录没有派生类、不需要多态，
    // 值语义最简单——emplace_back 直接构造，拷贝就是复制五个字段。
    std::vector<BorrowRecord> records;

    // 查找函数都是私有的：外部不需要知道我是线性遍历还是用 map 查，
    // 只要给编号、拿结果。这就是“信息隐藏”。
    LibraryResource* findResource(const std::string& id);
    const LibraryResource* findResource(const std::string& id) const;
    User* findUser(const std::string& id);
    const User* findUser(const std::string& id) const;
    Book* findBook(const std::string& isbn);

public:
    // 工厂方法：按类型创建具体资源，UI 不再包含 Book/Magazine/Digital 头文件。
    // 新增资源类型时，只需要在 .cpp 的这里加一个分支。
    static std::shared_ptr<LibraryResource> createResource(int type,
        const std::string& id,
        const std::string& title,
        int totalCopies);

    // 只读查询：返回 const 指针，调用方无法通过它改库存或字段。
    const LibraryResource* searchResource(const std::string& id) const;
    const User* searchUser(const std::string& id) const;

    // 资源管理接口：增、改、改数量、删。
    // 参数用 shared_ptr 传递，让容器和调用方共享同一份对象。
    bool addResource(const std::shared_ptr<LibraryResource>& resource);
    bool updateResource(const std::string& id,
        const std::string& title,
        const std::string& creator,
        const std::string& detail);
    bool changeResourceQuantity(const std::string& id, int quantity);
    bool deleteResource(const std::string& id);

    // 保留图书接口，便于兼容实验一、二中的调用方式。
    // 内部都转成通用资源接口，比如 searchBook 用 dynamic_cast 向下转型。
    // 现在菜单已经不走它们，保留是为了向下兼容，也是 RTTI 的一个示例。
    const Book* searchBook(const std::string& isbn) const;
    bool addBook(const Book& book);
    bool updateBook(const std::string& isbn,
        const std::string& title,
        const std::string& author,
        const std::string& publisher);
    bool deleteBook(const std::string& isbn);

    // 用户工厂：角色和上限的校验都留在业务层，main 不再自己 new Student/Teacher。
    bool addUser(int role,
        const std::string& id,
        const std::string& name,
        const std::string& department,
        int maxBorrowCount);

    bool updateUser(const std::string& id,
        const std::string& name,
        const std::string& department,
        int maxBorrowCount);

    // 借阅与归还：业务规则真正落地的地方。
    // 借阅要检查用户、资源、库存、借阅上限和日期合法性；
    // 归还必须有未还记录，并校验归还日期。
    bool borrowBook(const std::string& userId,
        const std::string& resourceId,
        const std::string& borrowDate);

    bool returnBook(const std::string& userId,
        const std::string& resourceId,
        const std::string& returnDate);

    // 逾期与罚款：允许天数和每天罚款由“资源虚函数 + 用户加成”共同决定，
    // 不再由调用方传参数，避免界面层改掉业务规则。
    // 带 BorrowRecord 参数的重载用于“查看某一条记录”，
    // 不会像按 user+resource 查询那样永远取最后一条。
    bool isOverdue(const BorrowRecord& record,
        const std::string& checkDate) const;

    double calculateFine(const BorrowRecord& record,
        const std::string& checkDate) const;

    bool isOverdue(const std::string& userId,
        const std::string& resourceId,
        const std::string& checkDate) const;

    double calculateFine(const std::string& userId,
        const std::string& resourceId,
        const std::string& checkDate) const;

    // 只读访问：返回值拷贝（只拷贝 shared_ptr，代价很小），
    // 元素类型是 const，外部只能看，不能改。
    std::vector<std::shared_ptr<const LibraryResource>> getResources() const;
    std::vector<std::shared_ptr<const User>> getUsers() const;
    const std::vector<BorrowRecord>& getRecords() const;

    // 持久化接口：三个 save / 三个 load，全部返回 bool，方便上层提示失败。
    // books.txt 里其实存的是全部资源（历史命名，见 .cpp 的说明）。
    bool saveBooks(const std::string& filename) const;
    bool loadBooks(const std::string& filename);
    bool saveUsers(const std::string& filename) const;
    bool loadUsers(const std::string& filename);
    bool saveRecords(const std::string& filename) const;
    bool loadRecords(const std::string& filename);
};
