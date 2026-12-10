// ============================================================
// BorrowRecord.h —— 一条借阅记录
// 记录“谁、借了什么、什么时候借、什么时候还、还没还”。
// 它是值对象：直接放在 vector<BorrowRecord> 里，
// 不需要指针、也不参与多态。
//
// 本版把日期校验收进类内部：isValidDate() 是统一的入口，
// markReturned() 自己检查“未还 + 日期合法 + 不早于借出日期”。
// ============================================================
#pragma once

#include <string>

class BorrowRecord {
private:
    std::string userId;
    std::string resourceId;
    std::string borrowDate;
    std::string returnDate;
    bool returned;

public:
    // 构造时只填借出信息，归还日期为空、状态为“未还”。
    BorrowRecord(const std::string& userId,
        const std::string& resourceId,
        const std::string& borrowDate);

    // 标记归还：已经还过、日期格式不对、或早于借出日期都返回 false。
    bool markReturned(const std::string& returnDate);

    const std::string& getUserId() const;
    const std::string& getResourceId() const;
    const std::string& getBorrowDate() const;
    const std::string& getReturnDate() const;
    bool isReturned() const;

    // 校验 "YYYY-MM-DD"，并且必须是真实存在的日历日期
    // （2026-02-30、2026-13-01 都会被拒绝）。
    static bool isValidDate(const std::string& text);

    // 逾期和罚款都依赖“天数差”：
    // 没还就用查询日期，还了就用归还日期，再和允许天数比较。
    bool isOverdue(const std::string& checkDate,
        int allowedDays = 30) const;

    double calculateFine(const std::string& checkDate,
        int allowedDays = 30,
        double dailyFine = 0.5) const;
};
