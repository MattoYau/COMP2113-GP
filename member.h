#pragma once

// A membership tier: whatever the tier, it must be able to price a stay.
class Member {
public:
    virtual ~Member() = default;
    virtual double calcFee(int minutes) const = 0;
};

// 20 HKD per started hour, minimum one hour.
class RegularMember : public Member {
public:
    double calcFee(int minutes) const override;
};

// First 30 minutes free (subtracted), then 10 HKD per started hour.
class VipMember : public Member {
public:
    double calcFee(int minutes) const override;
};

// Zone check
int canUseVipZone(int isVip);