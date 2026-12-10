// ============================================================
// DigitalResource.cpp —— 电子资源类的实现
// ============================================================
#define _CRT_SECURE_NO_WARNINGS

#include "DigitalResource.h"

#include <sstream>

DigitalResource::DigitalResource(const std::string& id,
    const std::string& title,
    const std::string& format,
    const std::string& url,
    int totalCopies)
    : LibraryResource(id, title, totalCopies),
    format(format),
    url(url) {
}

const std::string& DigitalResource::getFormat() const {
    return format;
}

const std::string& DigitalResource::getUrl() const {
    return url;
}

std::string DigitalResource::getType() const {
    return "Digital";
}

// 电子资源的显示：格式 + 地址。
std::string DigitalResource::displayInfo() const {
    std::ostringstream output;
    output << "[电子资源] " << getId() << " | " << getTitle()
        << " | 格式: " << format
        << " | 地址: " << url
        << " | 可借 " << getAvailableCopies() << "/" << getTotalCopies()
        << " | 借期 " << getLoanPeriodDays() << " 天";
    return output.str();
}

// 存盘时类型标签写 Digital，
// 读取时 LibrarySystem 据此 new 出 DigitalResource。
std::string DigitalResource::serialize() const {
    std::ostringstream output;
    output << getType() << "|" << getId() << "|" << getTitle() << "|"
        << format << "|" << url << "|"
        << getTotalCopies() << "|" << getAvailableCopies();
    return output.str();
}

// 修改标题、格式和访问地址。
bool DigitalResource::update(const std::string& newTitle,
    const std::string& newFormat,
    const std::string& newUrl) {
    if (newTitle.empty() || newFormat.empty() || newUrl.empty()) {
        return false;
    }

    if (!setTitle(newTitle)) {
        return false;
    }

    format = newFormat;
    url = newUrl;
    return true;
}

// 电子资源的借阅规则：借期 7 天，逾期每天 0.2 元。
int DigitalResource::getLoanPeriodDays() const {
    return 7;
}

double DigitalResource::getDailyFine() const {
    return 0.2;
}

std::pair<std::string, std::string> DigitalResource::getDetailLabels() const {
    return { "文件格式", "访问地址" };
}

bool DigitalResource::isValid() const {
    return LibraryResource::isValid() &&
        !format.empty() &&
        !url.empty();
}
