// ============================================================
// Book.h —— 图书类，继承自 LibraryResource
// 在基类的“编号 / 标题 / 副本数”之外，图书多出作者和出版社；
// 它重写纯虚函数，给出图书自己的显示、存盘、修改和借阅规则。
// ============================================================
#pragma once

#include "LibraryResource.h"

class Book : public LibraryResource {
// 只有 Book 用得到的字段放在 private，连派生类都不给看——
// 这是封装的第一层：数据藏起来，只能通过成员函数访问。
private:
    std::string author;
    std::string publisher;

public:
    Book(const std::string& isbn,
        const std::string& title,
        const std::string& author,
        const std::string& publisher,
        int totalCopies = 1);

    const std::string& getAuthor() const;
    const std::string& getPublisher() const;

    // override：函数签名必须和基类完全一致。
    // 写 override 的好处是编译器会检查，参数写错会直接报错，
    // 而不是悄悄变成“隐藏”基类函数、导致多态失效。
    std::string getType() const override;
    std::string displayInfo() const override;
    std::string serialize() const override;
    bool update(const std::string& title,
        const std::string& author,
        const std::string& publisher) override;

    // 图书借期 30 天，逾期每天 0.5 元。
    int getLoanPeriodDays() const override;
    double getDailyFine() const override;

    // 图书的两个专有字段名，供界面提示使用。
    std::pair<std::string, std::string> getDetailLabels() const override;

    bool isValid() const override;
};
