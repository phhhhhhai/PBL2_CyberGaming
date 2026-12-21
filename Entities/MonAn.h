#ifndef MONAN_H
#define MONAN_H

#include <string>
using namespace std;

class MonAn {
private:
    int id;
    string tenMon;
    double donGia;
    int status;

public:
    MonAn(int i = 0, string t = "", double g = 0, int st = 1)
        : id(i), tenMon(t), donGia(g), status(st) {}

    int getStatus() const { return status; }
    void setStatus(int st) { status = st; }

    int getId() const { return id; }
    string getTenMon() const { return tenMon; }
    double getDonGia() const { return donGia; }

    void setTenMon(string ten) { tenMon = ten; }
    void setDonGia(double gia) { donGia = gia; }
};

#endif