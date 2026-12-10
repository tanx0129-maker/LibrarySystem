// ============================================================
// Book.cpp —— 图书类的实现：构造、显示、序列化、修改、借阅规则
// ============================================================
#define _CRT_SECURE_NO_WARNINGS

#include "Book.h"

#include <sstream>

// 派生类构造：先调基类构造完成 id / title / 副本数，
// 再用初始化列表给自己两个字段赋值。顺序不能反。
Book::Book(const std::string& isbn,
    const std::string& title,
    const std::string& author,
    const std::string& publisher,
    int totalCopies)
    : LibraryResource(isbn, title, totalCopies),
    author(author),
    publisher(publisher) {
}

const std::string& Book::getAuthor() const {
    return author;
}

const std::string& Book::getPublisher() const {
    return publisher;
}

std::string Book::getType() const {
    return "Book";
}

// 显示格式由图书自己决定：作者 + 出版社。
// 这是虚函数，遍历资源列表时同一句 displayInfo() 会调到这里。
std::string Book::displayInfo() const {
    std::ostringstream output;
    output << "[图书] " << getId() << " | " << getTitle()
        << " | 作者: " << author
        << " | 出版社: " << publisher
        << " | 可借 " << getAvailableCopies() << "/" << getTotalCopies()
        << " | 借期 " << getLoanPeriodDays() << " 天";
    return output.str();
}

// 序列化：把对象变成一行竖线分隔的文本，第一段是类型标签 Book。
// 写文件时 LibrarySystem 只调用 serialize()，不关心是哪种资源，
// 所以以后新增资源类型，保存函数一行都不用改。
std::string Book::serialize() const {
    std::ostringstream output;
    output << getType() << "|" << getId() << "|" << getTitle() << "|"
        << author << "|" << publisher << "|"
        << getTotalCopies() << "|" << getAvailableCopies();
    return output.str();
}

// 修改：先检查三个字段都非空，再交给基类的 setTitle()。
// 全部校验通过后才落盘到成员，避免“改了一半”的半成品状态。
bool Book::update(const std::string& newTitle,
    const std::string& newAuthor,
    const std::string& newPublisher) {
    if (newTitle.empty() || newAuthor.empty() || newPublisher.empty()) {
        return false;
    }

    if (!setTitle(newTitle)) {
        return false;
    }

    author = newAuthor;
    publisher = newPublisher;
    return true;
}

// 图书的借阅规则：借期 30 天，逾期每天 0.5 元。
// 这两个值由具体资源决定，LibrarySystem 只通过基类指针调用。
int Book::getLoanPeriodDays() const {
    return 30;
}

double Book::getDailyFine() const {
    return 0.5;
}

std::pair<std::string, std::string> Book::getDetailLabels() const {
    return { "作者", "出版社" };
}

bool Book::isValid() const {
    return LibraryResource::isValid() &&
        !author.empty() &&
        !publisher.empty();
}
