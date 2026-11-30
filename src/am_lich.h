#pragma once
// Âm lịch Việt Nam (múi giờ +7), thuật toán của Hồ Ngọc Đức — tính trên bo, không cần mạng.
struct AmLich { int ngay, thang, nam; bool nhuan; };
AmLich am_lich(int ngay, int thang, int nam);
const char *can_chi_nam(int nam_am);   // "Bính Ngọ"
