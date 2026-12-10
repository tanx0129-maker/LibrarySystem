// ============================================================
// main.cpp —— 界面层
// 只做三件事：显示菜单、读输入、调用 LibrarySystem 的接口。
// 它不直接碰 vector、不直接改对象字段，也不包含任何具体资源/用户类；
// 对象创建、校验和多态规则全部由 LibrarySystem 与各派生类负责。
// ============================================================
#define _CRT_SECURE_NO_WARNINGS
#include <ctime>
#include <iostream>
#include <memory>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif
#include "CollectionUtils.h"
#include "LibrarySystem.h"

using namespace std;

// 统一处理整行输入，避免 cin 和 getline 混用。
string inputLine(const string& prompt) {
    cout << prompt;
    string value;
    getline(cin, value);
    return value;
}

// 读整数并校验：stoi 只解析前缀，所以用 position == text.size()
// 确认整串都是数字；不合法就提示并重新读，直到输入正确。
int inputInt(const string& prompt) {
    while (true) {
        string text = inputLine(prompt);
        try {
            size_t position = 0;
            int value = stoi(text, &position);
            if (position == text.size()) return value;
        }
        catch (...) {}
        cout << "请输入有效整数。\n";
    }
}

// 数量、借阅上限这类输入必须大于 0；0 和负数在这里就被挡住，
// 不再依赖后面的业务层去“兜底”。
int inputPositiveInt(const string& prompt) {
    while (true) {
        int value = inputInt(prompt);
        if (value > 0) return value;
        cout << "请输入大于 0 的整数。\n";
    }
}

// 统一输出结果：成功打印“操作成功”，失败打印传进来的提示语。
void showResult(bool success, const string& failure = "操作失败。") {
    cout << (success ? "操作成功。" : failure) << '\n';
}

// 读取资源类型、编号、标题、数量，再让具体资源自己给出两个专有字段名。
// UI 不再 if/else 判断“图书要作者、杂志要编辑”，新增资源类型时这里不用改。
shared_ptr<LibraryResource> createResourceFromInput() {
    int type = inputInt("资源类型（1-图书，2-杂志，3-电子资源）：");
    string id = inputLine("资源编号/ISBN：");
    string title = inputLine("标题：");
    int quantity = inputPositiveInt("资源数量：");

    auto resource = LibrarySystem::createResource(type, id, title, quantity);
    if (resource == nullptr) {
        cout << "资源类型不存在，或编号/标题为空。\n";
        return nullptr;
    }

    const auto labels = resource->getDetailLabels();
    string creator = inputLine(labels.first + "：");
    string detail = inputLine(labels.second + "：");

    if (!resource->update(title, creator, detail)) {
        cout << "专有字段不能为空。\n";
        return nullptr;
    }

    return resource;
}

// 遍历资源列表。循环里只有一句 displayInfo()，
// 没有任何 if 判断具体类型，但图书 / 杂志 / 电子资源会打印出三种格式。
void listResources(const LibrarySystem& library) {
    const auto resources = library.getResources();
    cout << "资源总数：" << countItems(resources) << '\n';
    if (resources.empty()) cout << "当前没有资源。\n";

    for (const auto& resource : resources) {
        if (resource != nullptr) cout << resource->displayInfo() << '\n';
    }
}

// 遍历用户：displayInfo() 内部调用虚函数 getRole()/getLoanPeriodBonus()，
// 学生打印 Student，教师打印 Teacher，并附带借期加成。
void listUsers(const LibrarySystem& library) {
    const auto users = library.getUsers();
    cout << "用户总数：" << countItems(users) << '\n';

    for (const auto& user : users) {
        if (user != nullptr) cout << user->displayInfo() << '\n';
    }
}

// 取当前日期，格式和文件里的 YYYY-MM-DD 一致。
// 查看未还记录是否逾期时，用今天作为截止日期。
string currentDate() {
    const time_t now = time(nullptr);
    tm localTime{};
#ifdef _WIN32
    localtime_s(&localTime, &now);
#else
    localtime_r(&now, &localTime);
#endif

    char buffer[11]{};
    strftime(buffer, sizeof(buffer), "%Y-%m-%d", &localTime);
    return buffer;
}

// 查看所有借阅记录：谁、借了什么、借出/归还日期、是否逾期、罚款。
// 管理员不需要先知道用户编号或资源编号，直接看全局记录。
void listBorrowRecords(const LibrarySystem& library) {
    const auto& records = library.getRecords();
    cout << "共 " << records.size() << " 条借阅记录";

    if (records.empty()) {
        cout << "。\n";
        return;
    }

    const string today = currentDate();
    cout << "（统计日期 " << today << "）：\n";

    size_t index = 0;
    for (const auto& record : records) {
        ++index;

        const User* user = library.searchUser(record.getUserId());
        const LibraryResource* resource =
            library.searchResource(record.getResourceId());

        cout << index << ". "
            << (user != nullptr ? user->getName() : record.getUserId())
            << "（" << record.getUserId() << "）借 "
            << (resource != nullptr ? resource->getTitle() : "资源已删除")
            << "（" << record.getResourceId() << "）"
            << " | 借出 " << record.getBorrowDate();

        if (record.isReturned()) {
            cout << " | 归还 " << record.getReturnDate();
        }
        else {
            cout << " | 未还";
        }

        const bool overdue = library.isOverdue(record, today);
        const double fine = library.calculateFine(record, today);

        if (record.isReturned()) {
            cout << (fine > 0.0 ? " | 逾期归还" : " | 按期归还");
        }
        else {
            cout << (overdue ? " | 已逾期" : " | 未逾期");
        }

        if (fine > 0.0) {
            cout << "，罚款 " << fine << " 元";
        }

        cout << '\n';
    }
}

// 查看某一本资源当前被谁借走：在“查询资源”时直接追加，
// 不用再输入用户编号逐个查。
void listResourceBorrowers(const LibrarySystem& library,
    const std::string& resourceId) {
    const string today = currentDate();
    bool found = false;

    for (const auto& record : library.getRecords()) {
        if (record.getResourceId() != resourceId || record.isReturned()) {
            continue;
        }

        const User* user = library.searchUser(record.getUserId());

        cout << "  借阅人："
            << (user != nullptr ? user->getName() : record.getUserId())
            << "（" << record.getUserId() << "）"
            << " | 借出 " << record.getBorrowDate()
            << " | " << (library.isOverdue(record, today) ? "已逾期" : "未逾期");

        const double fine = library.calculateFine(record, today);
        if (fine > 0.0) {
            cout << "，罚款 " << fine << " 元";
        }

        cout << '\n';
        found = true;
    }

    if (!found) {
        cout << "  当前没有未归还的借阅。\n";
    }
}

// 三个文件分别保存，全部成功才算成功。
void saveAll(const LibrarySystem& library) {
    bool resourcesSaved = library.saveBooks("books.txt");
    bool usersSaved = library.saveUsers("users.txt");
    bool recordsSaved = library.saveRecords("records.txt");

    showResult(resourcesSaved && usersSaved && recordsSaved,
        "保存失败，请检查文件路径和权限。");
}

// 程序入口：
//   1. 设置控制台编码（否则中文会乱码）
//   2. 构造 LibrarySystem，并从三个文件加载数据
//   3. 循环显示菜单、处理输入
//   4. 选 0 时先保存再退出
int main() {
#ifdef _WIN32
    // 源文件用 UTF-8 保存，控制台默认是 GBK，两边不一致就会乱码。
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    LibrarySystem library;

    // 加载失败不再静默：第一次运行没有文件是正常情况，
    // 但如果是文件损坏，用户至少能看到提示。
    if (!library.loadBooks("books.txt")) {
        cout << "提示：books.txt 不存在或格式错误，本次按空资源启动。\n";
    }
    if (!library.loadUsers("users.txt")) {
        cout << "提示：users.txt 不存在或格式错误，本次按空用户启动。\n";
    }
    if (!library.loadRecords("records.txt")) {
        cout << "提示：records.txt 不存在或格式错误，本次按空记录启动。\n";
    }

    while (true) {
        cout << "\n===== 图书馆借阅管理系统 =====\n"
            << "1. 查看资源    2. 添加资源    3. 查询资源\n"
            << "4. 修改资源    5. 删除资源    6. 添加用户\n"
            << "7. 查看用户    8. 借阅资源    9. 归还资源\n"
            << "10. 逾期与罚款 11. 保存数据   12. 修改资源数量\n"
            << "13. 修改用户   14. 借阅记录   0. 保存并退出\n";

        int choice = inputInt("请选择操作：");
        if (choice == 0) {
            saveAll(library);
            break;
        }

        switch (choice) {
        case 1:
            listResources(library);
            break;

        case 2: {
            auto resource = createResourceFromInput();
            if (resource != nullptr) {
                showResult(library.addResource(resource),
                    "资源添加失败，请检查编号是否重复或字段是否为空。");
            }
            break;
        }

        // 以下操作都先根据编号查找资源。
        case 3: case 4: case 5: case 12: {
            string id = inputLine("资源编号/ISBN：");
            const LibraryResource* resource = library.searchResource(id);

            if (resource == nullptr) {
                cout << "未找到资源。\n";
                break;
            }

            if (choice == 3) {
                cout << resource->displayInfo() << '\n';
                cout << "当前借阅：\n";
                listResourceBorrowers(library, id);
            }
            else if (choice == 4) {
                string title = inputLine("新标题：");
                const auto labels = resource->getDetailLabels();
                string creator = inputLine(labels.first + "：");
                string detail = inputLine(labels.second + "：");

                showResult(library.updateResource(id, title, creator, detail),
                    "修改失败，字段不能为空。");
            }
            else if (choice == 5) {
                showResult(library.deleteResource(id),
                    "删除失败，资源仍有借阅。");
            }
            else {
                int quantity = inputPositiveInt("新的资源总数量：");
                showResult(library.changeResourceQuantity(id, quantity),
                    "数量修改失败，不能小于当前借出数量。");
            }
            break;
        }

        // 添加与修改用户，共用基本信息输入。
        case 6: case 13: {
            int type = 0;
            if (choice == 6) {
                type = inputInt("用户类型（1-学生，2-教师）：");
                if (type != 1 && type != 2) {
                    cout << "用户类型不存在。\n";
                    break;
                }
            }

            string id = inputLine("用户编号：");
            string name = inputLine("姓名：");
            string department = inputLine("院系：");
            int limit = inputPositiveInt("最大借阅数量：");

            if (choice == 13) {
                showResult(library.updateUser(id, name, department, limit),
                    "修改失败，请检查用户是否存在或字段是否为空。");
            }
            else {
                showResult(library.addUser(type, id, name, department, limit),
                    "用户添加失败，请检查编号是否重复或字段是否为空。");
            }
            break;
        }

        case 7:
            listUsers(library);
            break;

        case 14:
            listBorrowRecords(library);
            break;

        // 借阅、归还和罚款查询，共用用户、资源和日期输入。
        case 8: case 9: case 10: {
            string userId = inputLine("用户编号：");
            string resourceId = inputLine("资源编号/ISBN：");
            string date = inputLine("日期（YYYY-MM-DD）：");

            if (choice == 8) {
                showResult(library.borrowBook(userId, resourceId, date),
                    "借阅失败，请检查用户、资源状态、借阅上限或日期格式。");
            }
            else if (choice == 9) {
                showResult(library.returnBook(userId, resourceId, date),
                    "归还失败，请检查借阅记录或日期格式。");
            }
            else {
                bool overdue = library.isOverdue(userId, resourceId, date);
                cout << "是否逾期：" << (overdue ? "是" : "否") << '\n'
                    << "罚款金额：" << library.calculateFine(userId, resourceId, date)
                    << " 元\n";
            }
            break;
        }

        case 11:
            saveAll(library);
            break;

        default:
            cout << "无效选项。\n";
        }
    }

    return 0;
}
