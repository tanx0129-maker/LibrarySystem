// ============================================================
// Magazine.h —— 杂志类，继承自 LibraryResource
// 专有字段是“编辑”和“期号”，显示、存盘和借阅规则都与图书不同。
// ============================================================
#pragma once

#include "LibraryResource.h"

class Magazine : public LibraryResource {
private:
    std::string editor;
    std::string issue;

public:
    Magazine(const std::string& id,
        const std::string& title,
        const std::string& editor,
        const std::string& issue,
        int totalCopies = 1);

    const std::string& getEditor() const;
    const std::string& getIssue() const;

    std::string getType() const override;
    std::string displayInfo() const override;
    std::string serialize() const override;
    bool update(const std::string& title,
        const std::string& editor,
        const std::string& issue) override;

    // 杂志借期 15 天，逾期每天 0.3 元。
    int getLoanPeriodDays() const override;
    double getDailyFine() const override;

    std::pair<std::string, std::string> getDetailLabels() const override;

    bool isValid() const override;
};
