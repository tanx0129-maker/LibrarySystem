// ============================================================
// DigitalResource.h —— 电子资源类（PDF、视频等）
// 专有字段是“文件格式”和“访问地址”。
// 它和图书、杂志放在同一个基类指针容器里，靠虚函数区分显示与借阅规则。
// ============================================================
#pragma once

#include "LibraryResource.h"

class DigitalResource : public LibraryResource {
private:
    std::string format;
    std::string url;

public:
    DigitalResource(const std::string& id,
        const std::string& title,
        const std::string& format,
        const std::string& url,
        int totalCopies = 1);

    const std::string& getFormat() const;
    const std::string& getUrl() const;

    std::string getType() const override;
    std::string displayInfo() const override;
    std::string serialize() const override;
    bool update(const std::string& title,
        const std::string& format,
        const std::string& url) override;

    // 电子资源借期 7 天，逾期每天 0.2 元。
    int getLoanPeriodDays() const override;
    double getDailyFine() const override;

    std::pair<std::string, std::string> getDetailLabels() const override;

    bool isValid() const override;
};
