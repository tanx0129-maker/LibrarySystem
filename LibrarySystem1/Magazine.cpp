// ============================================================
// Magazine.cpp —— 杂志类的实现
// ============================================================
#define _CRT_SECURE_NO_WARNINGS

#include "Magazine.h"

#include <sstream>

Magazine::Magazine(const std::string& id,
    const std::string& title,
    const std::string& editor,
    const std::string& issue,
    int totalCopies)
    : LibraryResource(id, title, totalCopies),
    editor(editor),
    issue(issue) {
}

const std::string& Magazine::getEditor() const {
    return editor;
}

const std::string& Magazine::getIssue() const {
    return issue;
}

std::string Magazine::getType() const {
    return "Magazine";
}

// 杂志的显示：编辑、期号。
// 和 Book::displayInfo 一比就能看出多态的意义：
// 同一个函数名，三种完全不同的输出。
std::string Magazine::displayInfo() const {
    std::ostringstream output;
    output << "[杂志] " << getId() << " | " << getTitle()
        << " | 编辑: " << editor
        << " | 期号: " << issue
        << " | 可借 " << getAvailableCopies() << "/" << getTotalCopies()
        << " | 借期 " << getLoanPeriodDays() << " 天";
    return output.str();
}

// 存盘同样是“类型标签 + 各字段”，第一段固定写 Magazine，
// 读取时靠这个标签决定造哪种对象。
std::string Magazine::serialize() const {
    std::ostringstream output;
    output << getType() << "|" << getId() << "|" << getTitle() << "|"
        << editor << "|" << issue << "|"
        << getTotalCopies() << "|" << getAvailableCopies();
    return output.str();
}

// 改的是标题、编辑和期号，不碰作者 / 出版社——那是 Book 的字段。
bool Magazine::update(const std::string& newTitle,
    const std::string& newEditor,
    const std::string& newIssue) {
    if (newTitle.empty() || newEditor.empty() || newIssue.empty()) {
        return false;
    }

    if (!setTitle(newTitle)) {
        return false;
    }

    editor = newEditor;
    issue = newIssue;
    return true;
}

// 杂志的借阅规则：借期 15 天，逾期每天 0.3 元。
int Magazine::getLoanPeriodDays() const {
    return 15;
}

double Magazine::getDailyFine() const {
    return 0.3;
}

std::pair<std::string, std::string> Magazine::getDetailLabels() const {
    return { "编辑", "期号" };
}

bool Magazine::isValid() const {
    return LibraryResource::isValid() &&
        !editor.empty() &&
        !issue.empty();
}
