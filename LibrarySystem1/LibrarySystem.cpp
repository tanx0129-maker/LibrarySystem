// ============================================================
// LibrarySystem.cpp —— 业务核心的实现
// 大致分四块：
//   1) 匿名命名空间里的工具函数（切分字符串、解析整数）
//   2) 查找与增删改
//   3) 借阅、归还、逾期、罚款
//   4) 三个文件的保存与读取
// ============================================================
#define _CRT_SECURE_NO_WARNINGS

#include "LibrarySystem.h"

#include "DigitalResource.h"
#include "Magazine.h"
#include "Student.h"
#include "Teacher.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <utility>

// 匿名命名空间：这里的 split / parseInteger 只在本文件可见，
// 相当于“文件内部的私有函数”，不会和其他文件的同名函数冲突。
namespace {
    // 按竖线切分一行文本，例如：
    // "Book|978001|C++程序设计|李华|高等教育出版社|1|1"
    // 用 stringstream + getline(..., '|')，不需要第三方库。
    // 注意：字段本身不能含竖线，否则会多切出一段（这是当前格式的局限）。
    std::vector<std::string> split(const std::string& line) {
        std::vector<std::string> result;
        std::stringstream stream(line);
        std::string value;

        while (std::getline(stream, value, '|')) {
            result.push_back(value);
        }

        return result;
    }

    // 把字符串转成 int，并要求“整个字符串都是数字”。
    // stoi 只转前缀（"12abc" 会得到 12），所以用 position == size 判断是否读完；
    // 转换失败会抛异常，这里统一 catch 掉、返回 false。
    bool parseInteger(const std::string& text, int& value) {
        try {
            size_t position = 0;
            value = std::stoi(text, &position);
            return position == text.size();
        }
        catch (...) {
            return false;
        }
    }
}

// 线性查找：编号相同就返回裸指针（不转移所有权，容器仍用 shared_ptr 持有）。
// 找不到返回 nullptr，调用方必须判空——项目里所有调用点都先判空了。
LibraryResource* LibrarySystem::findResource(const std::string& id) {
    for (const auto& resource : resources) {
        if (resource != nullptr && resource->getId() == id) {
            return resource.get();
        }
    }

    return nullptr;
}

// const 版本供 const 成员函数调用，返回 const 指针，
// 防止在只读接口里意外改到数据。
const LibraryResource* LibrarySystem::findResource(
    const std::string& id) const {
    for (const auto& resource : resources) {
        if (resource != nullptr && resource->getId() == id) {
            return resource.get();
        }
    }

    return nullptr;
}

// 同样的查找逻辑，对象换成 User。
User* LibrarySystem::findUser(const std::string& id) {
    for (const auto& user : users) {
        if (user != nullptr && user->getId() == id) {
            return user.get();
        }
    }

    return nullptr;
}

const User* LibrarySystem::findUser(const std::string& id) const {
    for (const auto& user : users) {
        if (user != nullptr && user->getId() == id) {
            return user.get();
        }
    }

    return nullptr;
}

Book* LibrarySystem::findBook(const std::string& isbn) {
    return dynamic_cast<Book*>(findResource(isbn));
}

// 工厂方法：把“根据类型创建具体对象”的逻辑收进业务层。
// main 只传一个整数类型，不再包含 Book/Magazine/Digital 的头文件。
std::shared_ptr<LibraryResource> LibrarySystem::createResource(
    int type,
    const std::string& id,
    const std::string& title,
    int totalCopies) {
    if (id.empty() || title.empty() || totalCopies < 1) {
        return nullptr;
    }

    if (type == 1) {
        return std::make_shared<Book>(id, title, "", "", totalCopies);
    }
    if (type == 2) {
        return std::make_shared<Magazine>(id, title, "", "", totalCopies);
    }
    if (type == 3) {
        return std::make_shared<DigitalResource>(id, title, "", "", totalCopies);
    }

    return nullptr;
}

// 对外接口：内部只是转发给 findResource，把“怎么找”留在私有函数里。
// 返回 const 指针，调用方无法通过它改数据。
const LibraryResource* LibrarySystem::searchResource(
    const std::string& id) const {
    return findResource(id);
}

const User* LibrarySystem::searchUser(const std::string& id) const {
    return findUser(id);
}

// 添加资源：先判空、再判重、再让资源自己检查字段是否完整。
// isValid() 是虚函数：Book 检查作者/出版社，Magazine 检查编辑/期号，
// DigitalResource 检查格式/地址，业务层不需要知道这些细节。
bool LibrarySystem::addResource(
    const std::shared_ptr<LibraryResource>& resource) {
    if (resource == nullptr ||
        !resource->isValid() ||
        findResource(resource->getId()) != nullptr) {
        return false;
    }

    resources.push_back(resource);
    return true;
}

// 修改资源：先按编号找到对象，再调用它的虚函数 update()。
// update() 自己负责“字段不能为空”，失败返回 false。
bool LibrarySystem::updateResource(const std::string& id,
    const std::string& title,
    const std::string& creator,
    const std::string& detail) {
    LibraryResource* resource = findResource(id);

    if (resource == nullptr) {
        return false;
    }

    return resource->update(title, creator, detail);
}

// 改数量：具体校验在 LibraryResource::changeQuantity 里（不能小于已借出）。
bool LibrarySystem::changeResourceQuantity(const std::string& id,
    int quantity) {
    LibraryResource* resource = findResource(id);
    return resource != nullptr && resource->changeQuantity(quantity);
}

// 删除资源：只允许删除“全部副本都在库”的资源。
// 判断依据是 可借数 == 总数；只要有一本借出去就拒绝，
// 否则借阅记录会指向一个不存在的资源。
bool LibrarySystem::deleteResource(const std::string& id) {
    LibraryResource* resource = findResource(id);

    if (resource == nullptr ||
        resource->getAvailableCopies() != resource->getTotalCopies()) {
        return false;
    }

    // erase-remove 惯用法：
    // remove_if 把要保留的元素往前挪，返回新的逻辑结尾；
    // 再 erase 掉后面那段“垃圾”区间。
    auto position = std::remove_if(
        resources.begin(),
        resources.end(),
        [&](const std::shared_ptr<LibraryResource>& item) {
            return item != nullptr && item->getId() == id;
        }
    );

    if (position == resources.end()) {
        return false;
    }

    resources.erase(position, resources.end());
    return true;
}

// dynamic_cast：运行时检查这个基类指针到底是不是 Book。
// 是就返回 Book*，不是就返回 nullptr。
const Book* LibrarySystem::searchBook(const std::string& isbn) const {
    return dynamic_cast<const Book*>(findResource(isbn));
}

bool LibrarySystem::addBook(const Book& book) {
    return addResource(std::make_shared<Book>(book));
}

bool LibrarySystem::updateBook(const std::string& isbn,
    const std::string& title,
    const std::string& author,
    const std::string& publisher) {
    Book* book = findBook(isbn);

    if (book == nullptr) {
        return false;
    }

    return book->update(title, author, publisher);
}

bool LibrarySystem::deleteBook(const std::string& isbn) {
    if (searchBook(isbn) == nullptr) {
        return false;
    }

    return deleteResource(isbn);
}

// 添加用户：角色、编号、姓名、院系、上限都在业务层校验，
// main 不再自己 new Student/Teacher，也不再把非法上限传进来。
bool LibrarySystem::addUser(int role,
    const std::string& id,
    const std::string& name,
    const std::string& department,
    int maxBorrowCount) {
    if (id.empty() ||
        name.empty() ||
        department.empty() ||
        !User::isValidMaxBorrowCount(maxBorrowCount) ||
        findUser(id) != nullptr) {
        return false;
    }

    if (role == 1) {
        users.push_back(std::make_shared<Student>(
            id, name, department, maxBorrowCount));
        return true;
    }

    if (role == 2) {
        users.push_back(std::make_shared<Teacher>(
            id, name, department, maxBorrowCount));
        return true;
    }

    return false;
}

// 修改用户：先统一校验，再调用 User 的 set 接口。
// 规则放在 User 里，addUser / updateUser / loadUsers 三处保持一致。
bool LibrarySystem::updateUser(const std::string& id,
    const std::string& name,
    const std::string& department,
    int maxBorrowCount) {
    User* user = findUser(id);

    if (user == nullptr ||
        name.empty() ||
        department.empty() ||
        !User::isValidMaxBorrowCount(maxBorrowCount)) {
        return false;
    }

    user->setName(name);
    user->setDepartment(department);
    user->setMaxBorrowCount(maxBorrowCount);
    return true;
}

// 借阅的完整规则：
//   1. 借阅日期必须是合法的 YYYY-MM-DD
//   2. 资源和用户都存在
//   3. 资源还有可借副本
//   4. 该用户未归还的记录数 < 最大借阅数
//   5. 扣减副本、写一条借阅记录
// 任何一步不满足都返回 false，由界面层给出提示。
bool LibrarySystem::borrowBook(const std::string& userId,
    const std::string& resourceId,
    const std::string& borrowDate) {
    if (!BorrowRecord::isValidDate(borrowDate)) {
        return false;
    }

    LibraryResource* resource = findResource(resourceId);
    User* user = findUser(userId);

    if (resource == nullptr || user == nullptr || !resource->isAvailable()) {
        return false;
    }

    // 统计“未归还”的记录：已还的记录不占额度。
    int activeBorrowCount = 0;
    for (const auto& record : records) {
        if (record.getUserId() == userId && !record.isReturned()) {
            ++activeBorrowCount;
        }
    }

    if (activeBorrowCount >= user->getMaxBorrowCount() ||
        !resource->borrowCopy()) {
        return false;
    }

    // emplace_back 直接在容器尾部构造对象，
    // 比 push_back(BorrowRecord(...)) 少一次临时对象的构造和拷贝。
    records.emplace_back(userId, resourceId, borrowDate);
    return true;
}

// 归还：找到该用户、该资源、还没归还的那条记录，
// 先恢复库存，再标记归还；标记失败就把库存回滚，保持两步一致。
bool LibrarySystem::returnBook(const std::string& userId,
    const std::string& resourceId,
    const std::string& returnDate) {
    if (!BorrowRecord::isValidDate(returnDate)) {
        return false;
    }

    LibraryResource* resource = findResource(resourceId);

    if (resource == nullptr) {
        return false;
    }

    for (auto& record : records) {
        if (record.getUserId() == userId &&
            record.getResourceId() == resourceId &&
            !record.isReturned()) {
            if (!resource->returnCopy()) {
                return false;
            }

            if (!record.markReturned(returnDate)) {
                resource->borrowCopy();
                return false;
            }

            return true;
        }
    }

    return false;
}

// 逾期查询：从后往前找最近一条该用户该资源的记录。
// 用反向迭代器 rbegin / rend，是因为同一本书可能被借还多次，
// 我们关心的是最后一次。
// 允许天数 = 资源借期（虚函数） + 用户借期加成（虚函数）。
bool LibrarySystem::isOverdue(const std::string& userId,
    const std::string& resourceId,
    const std::string& checkDate) const {
    for (auto record = records.rbegin();
        record != records.rend();
        ++record) {
        if (record->getUserId() == userId &&
            record->getResourceId() == resourceId) {
            return isOverdue(*record, checkDate);
        }
    }

    return false;
}

// 针对“某一条记录”的逾期判断：查看历史记录时不能再用
// 按 user+resource 取最后一条的做法，否则同一本书借还多次会全部显示成最后一次。
bool LibrarySystem::isOverdue(const BorrowRecord& record,
    const std::string& checkDate) const {
    int allowedDays = 30;
    const LibraryResource* resource = findResource(record.getResourceId());
    const User* user = findUser(record.getUserId());

    if (resource != nullptr) {
        allowedDays = resource->getLoanPeriodDays();
    }
    if (user != nullptr) {
        allowedDays += user->getLoanPeriodBonus();
    }

    return record.isOverdue(checkDate, allowedDays);
}

// 罚款查询：同样取最近一条记录，具体算法在 BorrowRecord::calculateFine 里，
// 这里负责按资源类型取每天罚款、按用户角色取借期加成。
double LibrarySystem::calculateFine(const std::string& userId,
    const std::string& resourceId,
    const std::string& checkDate) const {
    for (auto record = records.rbegin();
        record != records.rend();
        ++record) {
        if (record->getUserId() == userId &&
            record->getResourceId() == resourceId) {
            return calculateFine(*record, checkDate);
        }
    }

    return 0.0;
}

double LibrarySystem::calculateFine(const BorrowRecord& record,
    const std::string& checkDate) const {
    int allowedDays = 30;
    double dailyFine = 0.5;
    const LibraryResource* resource = findResource(record.getResourceId());
    const User* user = findUser(record.getUserId());

    if (resource != nullptr) {
        allowedDays = resource->getLoanPeriodDays();
        dailyFine = resource->getDailyFine();
    }
    if (user != nullptr) {
        allowedDays += user->getLoanPeriodBonus();
    }

    return record.calculateFine(checkDate, allowedDays, dailyFine);
}

// 只读访问：拷贝一份 shared_ptr（不拷贝对象本体），元素类型是 const，
// 外部拿到后只能调用 const 成员，无法改库存或字段。
std::vector<std::shared_ptr<const LibraryResource>>
LibrarySystem::getResources() const {
    std::vector<std::shared_ptr<const LibraryResource>> result;
    result.reserve(resources.size());

    for (const auto& resource : resources) {
        result.push_back(resource);
    }

    return result;
}

std::vector<std::shared_ptr<const User>> LibrarySystem::getUsers() const {
    std::vector<std::shared_ptr<const User>> result;
    result.reserve(users.size());

    for (const auto& user : users) {
        result.push_back(user);
    }

    return result;
}

const std::vector<BorrowRecord>& LibrarySystem::getRecords() const {
    return records;
}

// 保存资源：打开文件 → 逐个对象调用虚函数 serialize() → 每行一条。
// 最后显式 close() 并检查流状态：写满磁盘、权限不足等问题都会被发现，
// 不会出现“函数返回成功但文件只写了一半”的情况。
bool LibrarySystem::saveBooks(const std::string& filename) const {
    std::ofstream file(filename);

    if (!file.is_open()) {
        return false;
    }

    for (const auto& resource : resources) {
        if (resource != nullptr) {
            file << resource->serialize() << '\n';
        }
    }

    file.close();
    return !file.fail();
}

// 读取资源：整行读入 → 按竖线切开 → 看第一段类型标签 →
// new 出对应的派生类。这是“文件里只有文本、内存里恢复成多态对象”
// 的关键一步。任何一行解析失败都返回 false，现有数据不会被改坏。
bool LibrarySystem::loadBooks(const std::string& filename) {
    std::ifstream file(filename);

    if (!file.is_open()) {
        return false;
    }

    std::vector<std::shared_ptr<LibraryResource>> loadedResources;
    std::string line;

    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        const auto parts = split(line);
        std::shared_ptr<LibraryResource> resource;

        try {
            // 兼容实验二的旧格式：isbn|title|author|publisher|available
            // 共 5 段、没有类型标签，按 Book 处理。
            if (parts.size() == 5) {
                if (parts[4] != "0" && parts[4] != "1") {
                    return false;
                }

                auto book = std::make_shared<Book>(
                    parts[0], parts[1], parts[2], parts[3]);
                if (!book->restoreInventory(1, parts[4] == "1" ? 1 : 0)) {
                    return false;
                }
                resource = book;
            }
            // 新格式：7 段，第一段是类型标签。
            // 第 6 段是总数、第 7 段是可借数，交给 restoreInventory 校验。
            else if (parts.size() == 7 && parts[0] == "Book") {
                const int total = std::stoi(parts[5]);
                const int available = std::stoi(parts[6]);
                auto book = std::make_shared<Book>(
                    parts[1], parts[2], parts[3], parts[4], total);
                if (!book->restoreInventory(total, available)) {
                    return false;
                }
                resource = book;
            }
            // 杂志、电子资源同理，只是 make_shared 的具体类型不同。
            // 三个分支合起来，就是“按标签重建派生对象”的工厂逻辑。
            else if (parts.size() == 7 && parts[0] == "Magazine") {
                const int total = std::stoi(parts[5]);
                const int available = std::stoi(parts[6]);
                auto magazine = std::make_shared<Magazine>(
                    parts[1], parts[2], parts[3], parts[4], total);
                if (!magazine->restoreInventory(total, available)) {
                    return false;
                }
                resource = magazine;
            }
            else if (parts.size() == 7 && parts[0] == "Digital") {
                const int total = std::stoi(parts[5]);
                const int available = std::stoi(parts[6]);
                auto digital = std::make_shared<DigitalResource>(
                    parts[1], parts[2], parts[3], parts[4], total);
                if (!digital->restoreInventory(total, available)) {
                    return false;
                }
                resource = digital;
            }
            else {
                return false;
            }
        }
        // 为什么这里要 catch：stoi 遇到非数字会抛异常，
        // 统一截住并返回 false，比让程序直接崩掉好。
        catch (...) {
            return false;
        }

        if (!resource->isValid()) {
            return false;
        }

        loadedResources.push_back(resource);
    }

    file.close();

    // 关键：先把所有行读进临时 vector，全部成功后才整体替换成员。
    // 如果中途某行失败直接 return，原来的数据不会被改坏一半。
    resources = std::move(loadedResources);
    return true;
}

// 保存用户：类型标签用的是虚函数 getRole() 的返回值，
// 所以一行就是 "Student|编号|姓名|院系|上限"。
bool LibrarySystem::saveUsers(const std::string& filename) const {
    std::ofstream file(filename);

    if (!file.is_open()) {
        return false;
    }

    for (const auto& user : users) {
        if (user != nullptr) {
            file << user->getRole() << "|"
                << user->getId() << "|"
                << user->getName() << "|"
                << user->getDepartment() << "|"
                << user->getMaxBorrowCount() << '\n';
        }
    }

    file.close();
    return !file.fail();
}

// 读取用户：5 段，按第一段决定造 Student 还是 Teacher。
// 上限必须在 1～100；遇到不认识的类型标签或非法上限直接返回 false，
// 宁可报错也不悄悄丢数据。
bool LibrarySystem::loadUsers(const std::string& filename) {
    std::ifstream file(filename);

    if (!file.is_open()) {
        return false;
    }

    std::vector<std::shared_ptr<User>> loadedUsers;
    std::string line;

    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        const auto parts = split(line);
        int maxBorrowCount = 0;

        if (parts.size() != 5 ||
            parts[1].empty() || parts[2].empty() || parts[3].empty() ||
            !parseInteger(parts[4], maxBorrowCount) ||
            !User::isValidMaxBorrowCount(maxBorrowCount)) {
            return false;
        }

        if (parts[0] == "Student") {
            loadedUsers.push_back(std::make_shared<Student>(
                parts[1], parts[2], parts[3], maxBorrowCount));
        }
        else if (parts[0] == "Teacher") {
            loadedUsers.push_back(std::make_shared<Teacher>(
                parts[1], parts[2], parts[3], maxBorrowCount));
        }
        else {
            return false;
        }
    }

    file.close();
    users = std::move(loadedUsers);
    return true;
}

// 保存借阅记录：最后一段用 1/0 表示是否已归还。
bool LibrarySystem::saveRecords(const std::string& filename) const {
    std::ofstream file(filename);

    if (!file.is_open()) {
        return false;
    }

    for (const auto& record : records) {
        file << record.getUserId() << "|"
            << record.getResourceId() << "|"
            << record.getBorrowDate() << "|"
            << record.getReturnDate() << "|"
            << (record.isReturned() ? "1" : "0") << '\n';
    }

    file.close();
    return !file.fail();
}

// 读取记录：最后一段是 "1" 说明已还，用 markReturned 把日期补回去；
// 是 "0" 就保持未还状态；其他值视为文件损坏，返回 false。
// 借出日期、归还日期都要通过 BorrowRecord::isValidDate 校验。
bool LibrarySystem::loadRecords(const std::string& filename) {
    std::ifstream file(filename);

    if (!file.is_open()) {
        return false;
    }

    std::vector<BorrowRecord> loadedRecords;
    std::string line;

    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        const auto parts = split(line);
        if (parts.size() != 5 ||
            parts[0].empty() || parts[1].empty() ||
            !BorrowRecord::isValidDate(parts[2])) {
            return false;
        }

        BorrowRecord record(parts[0], parts[1], parts[2]);
        if (parts[4] == "1") {
            if (!record.markReturned(parts[3])) {
                return false;
            }
        }
        else if (parts[4] != "0") {
            return false;
        }

        loadedRecords.push_back(record);
    }

    file.close();
    records = std::move(loadedRecords);
    return true;
}
