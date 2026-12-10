// ============================================================
// BorrowRecord.cpp —— 借阅记录的实现，重点是日期处理
// ============================================================
#define _CRT_SECURE_NO_WARNINGS
#include <ctime>
#include <iomanip>
#include <sstream>
#include "BorrowRecord.h"

namespace {
    // 把 "YYYY-MM-DD" 解析成 std::tm，并做两层校验：
    //   1) 长度、分隔符、月份/日期范围；
    //   2) mktime 归一化后再比对一次，拒绝 2026-02-30 这类“看起来合法
    //      但日历上不存在”的日期。
    // tm_hour 设成 12 是为了避开夏令时切换那天的边界误差；
    // tm_isdst = -1 让系统自己判断是否处于夏令时。
    bool parseDate(const std::string& text, std::tm& date) {
        if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
            return false;
        }

        date = {};
        date.tm_isdst = -1;

        std::istringstream input(text);
        input >> std::get_time(&date, "%Y-%m-%d");

        if (input.fail()) {
            return false;
        }

        // get_time 只读到日期部分；后面还有字符说明格式不对。
        if (input.peek() != std::char_traits<char>::eof()) {
            return false;
        }

        if (date.tm_mon < 0 || date.tm_mon > 11 ||
            date.tm_mday < 1 || date.tm_mday > 31) {
            return false;
        }

        date.tm_hour = 12;

        std::tm copy = date;
        const std::time_t time = std::mktime(&copy);
        if (time == static_cast<std::time_t>(-1)) {
            return false;
        }

        const std::tm* normalizedPtr = std::localtime(&time);
        if (normalizedPtr == nullptr) {
            return false;
        }

        const std::tm normalized = *normalizedPtr;
        return normalized.tm_year == date.tm_year &&
            normalized.tm_mon == date.tm_mon &&
            normalized.tm_mday == date.tm_mday;
    }

    // 两个日期相差多少天：都转成 time_t（秒），相减再除以 86400。
    // 解析失败返回 -1，上层据此认为“无法判断”，不会误判成逾期。
    int daysBetween(const std::string& start,
        const std::string& end) {
        std::tm startDate{};
        std::tm endDate{};

        if (!parseDate(start, startDate) ||
            !parseDate(end, endDate)) {
            return -1;
        }

        return static_cast<int>(
            std::difftime(
                std::mktime(&endDate),
                std::mktime(&startDate)
            ) / (24 * 60 * 60)
            );
    }
}

// 初始化列表：借出日期已知，归还日期为空串，returned = false。
BorrowRecord::BorrowRecord(const std::string& userId,
    const std::string& resourceId,
    const std::string& borrowDate)
    : userId(userId),
    resourceId(resourceId),
    borrowDate(borrowDate),
    returnDate(""),
    returned(false) {
}

// 还书时调用：只有“当前未还 + 日期合法 + 不早于借出日期”才落状态。
bool BorrowRecord::markReturned(const std::string& newReturnDate) {
    if (returned ||
        !isValidDate(newReturnDate) ||
        daysBetween(borrowDate, newReturnDate) < 0) {
        return false;
    }

    returnDate = newReturnDate;
    returned = true;
    return true;
}

const std::string& BorrowRecord::getUserId() const {
    return userId;
}

const std::string& BorrowRecord::getResourceId() const {
    return resourceId;
}

const std::string& BorrowRecord::getBorrowDate() const {
    return borrowDate;
}

const std::string& BorrowRecord::getReturnDate() const {
    return returnDate;
}

bool BorrowRecord::isReturned() const {
    return returned;
}

bool BorrowRecord::isValidDate(const std::string& text) {
    std::tm date{};
    return parseDate(text, date);
}

// 逾期判断：
//   endDate = 已还 ? 归还日期 : 查询日期
//   天数 > allowedDays 才算逾期，正好 allowedDays 天不算。
// allowedDays 由 LibrarySystem 按“资源借期 + 用户加成”算好后传进来。
bool BorrowRecord::isOverdue(const std::string& checkDate,
    int allowedDays) const {
    const std::string& endDate =
        returned ? returnDate : checkDate;

    const int days = daysBetween(borrowDate, endDate);

    return days >= 0 && days > allowedDays;
}

// 罚款 =（实际天数 - 允许天数）× 每天罚款。
// 没超期、日期非法或日罚款非正数时返回 0，避免出现负数罚款。
double BorrowRecord::calculateFine(const std::string& checkDate,
    int allowedDays,
    double dailyFine) const {
    const std::string& endDate =
        returned ? returnDate : checkDate;

    const int days = daysBetween(borrowDate, endDate);

    if (days < 0 || days <= allowedDays || dailyFine <= 0) {
        return 0.0;
    }

    return (days - allowedDays) * dailyFine;
}
