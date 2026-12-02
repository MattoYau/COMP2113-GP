#include "member.h"

double RegularMember::calcFee(int minutes) const {
    int hours = (minutes + 59) / 60;
    if (hours < 1) hours = 1;
    return hours * 20;
}

double VipMember::calcFee(int minutes) const {
    if (minutes <= 30) return 0;
    int hours = (minutes - 30 + 59) / 60;
    return hours * 10;
}

int canUseVipZone(int isVip) {
    if (isVip == 1) return 1;
    return 0;
}