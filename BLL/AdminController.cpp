#include "AdminController.h"
#include "../DAL/FileManager.h"
#include <cstdio> 
#include <algorithm>
#include "ClientController.h"

AdminController::AdminController(DoublyLinkedList<User*>& users, DoublyLinkedList<DatLich*>& bookings,
                                 DoublyLinkedList<MonAn*>& foods, DoublyLinkedList<MayTram*>& machines,
                                 HashTable<string, User*>& phoneIdx, HashTable<int, User*>& idIdx,
                                 AVLTree<int, MayTram*>& machineIdx)
    : dsTaiKhoan(users), dsDatLich(bookings), dsMon(foods), dsMay(machines),
      userByPhone(phoneIdx), userById(idIdx), machineById(machineIdx) {}

User* AdminController::findUserByPhone(const string& phone) {
    User** found = userByPhone.search(phone);
    return (found != nullptr) ? *found : nullptr;
}

Client* AdminController::findClientByPhone(const string& phone) {
    return dynamic_cast<Client*>(findUserByPhone(phone)); 
}

Client* AdminController::findClientById(int id) {
    User** found = userById.search(id);
    return (found != nullptr) ? dynamic_cast<Client*>(*found) : nullptr;
}

MayTram* AdminController::findMachineById(int id, bool includeDeleted) {
    MayTram** found = machineById.search(id);
    if (found == nullptr) return nullptr;
    if (!includeDeleted && (*found)->getStatus() == 0) return nullptr;
    return *found;
}

MayTram* AdminController::findMachineByUsername(const string& username) {
    for (Node<MayTram*>* p = dsMay.getHead(); p != nullptr; p = p->next) {
        if (p->data->getStatus() == 1 &&
            p->data->getCurrentClient() != nullptr &&
            p->data->getCurrentClient()->getUsername() == username) {
            return p->data;
        }
    }
    return nullptr;
}

bool AdminController::isValidPhoneNumber(string phone) {
    if (phone.length() != 10 || phone[0] != '0' || phone[1] == '0') return false;
    for (char c : phone) if (c < '0' || c > '9') return false;
    return true;
}

bool AdminController::isDuplicateUser(string phone) {
    return findUserByPhone(phone) != nullptr;
}

int AdminController::addTaiKhoan(string phone, string pass, double initialBalance, string thoiGianLog) {
    if (!isValidPhoneNumber(phone)) return -1;
    if (pass.empty()) return -2; 
    if (initialBalance < 10000) return -3; 
    if (initialBalance > 10000000) return -4; 
    if (isDuplicateUser(phone)) return 0; 

    int newId = 1;
    if (dsTaiKhoan.getSize() > 0) newId = dsTaiKhoan.getTail()->data->getId() + 1;
    Client* newClient = new Client(newId, phone, pass, initialBalance);
    dsTaiKhoan.addTail(newClient);
    userByPhone.insertOrUpdate(phone, newClient);
    userById.insertOrUpdate(newId, newClient);
    if (!thoiGianLog.empty()) {
        FileManager::logDoanhThu(thoiGianLog, "NAP", newId, "Nap_Tien_Tao_Tai_Khoan", 1, initialBalance);
    }
    return 1;
}

bool AdminController::napTien(string username, double amount, string thoiGianLog) {
    if (amount <= 0 || amount > 5000000) return false;
    Client* c = findClientByPhone(username);
    if (c == nullptr) return false;
    if (c->getSoDu() + amount > 10000000) return false;
    c->setSoDu(c->getSoDu() + amount);
    if (!thoiGianLog.empty()) {
        FileManager::logDoanhThu(thoiGianLog, "NAP", c->getId(), "Nap_Tien_Truc_Tiep", 1, amount);
    }
    return true;
}

bool AdminController::updatePassword(string username, string newPass) {
    User* u = findUserByPhone(username);
    if (u) {
        u->setPassword(newPass);
        return true;
    }
    return false;
}

int AdminController::assignSeat(string username, int idMay, int currentHour) {
    if (currentHour < 8 || currentHour >= 22) return -6;
    Client* targetClient = findClientByPhone(username);
    if (!targetClient) return -4;
    if (targetClient->getStatus() == 0) return -5;
    MayTram* m = findMachineById(idMay);
    if (!m) return -1;
    if (m->getTrangThai() != 0) return -2;
    double gia1Gio = (m->getLoaiMay() == 0) ? 10000 : ((m->getLoaiMay() == 1) ? 14000 : 20000);
    if (targetClient->getSoDu() < gia1Gio) return -3;
    m->assignClient(targetClient);
    return 1;
}

bool AdminController::isMachineInBooking(int idMay) {
    for (Node<DatLich*>* p = dsDatLich.getHead(); p != nullptr; p = p->next) {
        if (p->data->getIdMay() == idMay && p->data->getTrangThai() == 1) {
            return true;
        }
    }
    return false;
}

int AdminController::changeMachine(int srcId, int destId) {
    MayTram* srcM = findMachineById(srcId);
    MayTram* destM = findMachineById(destId);
    if (!srcM || !destM) return -1;
    if (destM->getTrangThai() != 0) return -2;
    Client* cUser = srcM->getCurrentClient();
    if (!cUser) return -1;
    if (isMachineInBooking(srcId)) return -5; 
    double gia1Gio = (destM->getLoaiMay() == 0) ? 10000 : ((destM->getLoaiMay() == 1) ? 14000 : 20000);
    if (cUser->getSoDu() < gia1Gio) return -3;
    int oldState = srcM->getTrangThai();
    destM->assignClient(cUser);
    destM->setTrangThai(oldState);
    srcM->freeMachine();
    srcM->setTrangThai(2); 

    return 1;
}

int AdminController::validateAndAddMonAn(string tenMon, string giaStr) {
    if (tenMon.empty() || giaStr.empty()) return -1; 
    if (giaStr.length() < 4 || giaStr.substr(giaStr.length() - 3) != "000") return -2; 
    try {
        double gia = std::stod(giaStr); 
        if (gia <= 0) return -3; 
        return addMonAn(tenMon, gia); 
    } catch (...) {
        return 0; 
    }
}

int AdminController::addMonAn(string tenMon, double donGia) {
    if (donGia <= 0) return 0;
    int maxId = 0;
    for (Node<MonAn*>* p = dsMon.getHead(); p != nullptr; p = p->next) {
        if (p->data->getId() > maxId) maxId = p->data->getId();
    }
    dsMon.addTail(new MonAn(maxId + 1, tenMon, donGia, 1));
    return 1;
}

bool AdminController::updateMonAn(int idSua, string tenMonMoi, double donGiaMoi) {
    if (donGiaMoi <= 0) return false;
    for (Node<MonAn*>* p = dsMon.getHead(); p != nullptr; p = p->next) {
        if (p->data->getId() == idSua) {
            p->data->setTenMon(tenMonMoi);
            p->data->setDonGia(donGiaMoi);
            return true;
        }
    }
    return false;
}

bool AdminController::deleteMonAn(int idXoa) {
    for (Node<MonAn*>* p = dsMon.getHead(); p != nullptr; p = p->next) {
        if (p->data->getId() == idXoa && p->data->getStatus() == 1) {
            p->data->setStatus(0);
            return true;
        }
    }
    return false;
}

bool AdminController::restoreMonAn(int idKhoiPhuc) {
    for (Node<MonAn*>* p = dsMon.getHead(); p != nullptr; p = p->next) {
        if (p->data->getId() == idKhoiPhuc && p->data->getStatus() == 0) {
            p->data->setStatus(1);
            return true;
        }
    }
    return false;
}

Vector<MonAn*> AdminController::layDanhSachMonHoatDong() {
    Vector<MonAn*> res;
    for (Node<MonAn*>* p = dsMon.getHead(); p != nullptr; p = p->next) {
        if (p->data->getStatus() == 1) res.push_back(p->data);
    }
    return res;
}

Vector<MonAn*> AdminController::layDanhSachMonDaXoa() {
    Vector<MonAn*> res;
    for (Node<MonAn*>* p = dsMon.getHead(); p != nullptr; p = p->next) {
        if (p->data->getStatus() == 0) res.push_back(p->data);
    }
    return res;
}

bool AdminController::deleteTaiKhoan(string username, Queue<Order*>& ordersQueue) {
    User* u = findUserByPhone(username);
    if (u) {
        if (u->getRoleId() == 1) return false;
        int targetId = u->getId();
        u->setStatus(0); 

        MayTram* m = findMachineByUsername(username);
        if (m) m->freeMachine();

        Node<DatLich*>* bNode = dsDatLich.getHead();
        while (bNode != nullptr) {
            Node<DatLich*>* nextNode = bNode->next;
            if (bNode->data->getUserId() == targetId) {
                if (bNode->data->getTrangThai() == 0) {
                    MayTram* bookM = findMachineById(bNode->data->getIdMay());
                    if (bookM && bookM->getTrangThai() == 4) bookM->setTrangThai(0);
                }
                delete bNode->data; 
                dsDatLich.remove(bNode);
            }
            bNode = nextNode;
        }

        Queue<Order*> tempQueue;
        while (!ordersQueue.isEmpty()) {
            Order* o = ordersQueue.dequeue();
            if (o->getUserId() == targetId) {
                delete o; 
            } else {
                tempQueue.enqueue(o); 
            }
        }
        while (!tempQueue.isEmpty()) ordersQueue.enqueue(tempQueue.dequeue());

        return true;
    }
    return false;
}

int AdminController::restoreTaiKhoan(string username, string oldPass) {
    if (username.empty()) return -1;
    User* u = findUserByPhone(username);
    if (!u || u->getStatus() != 0) return -1;
    if (u->getPassword() != oldPass) return -2;
    u->setStatus(1);
    return 1;
}

bool AdminController::deleteBooking(int bookingId) {
    for (Node<DatLich*>* node = dsDatLich.getHead(); node != nullptr; node = node->next) {
        DatLich* b = node->data;
        if (b->getId() == bookingId) {
            if (b->getTrangThai() == 1 || b->getTrangThai() == 2) {
                return false; 
            }
            
            MayTram* m = findMachineById(b->getIdMay());
            if (m != nullptr) {
                if (b->getTrangThai() == 0 && m->getTrangThai() == 4) {
                    m->setTrangThai(0); 
                }
            }
            delete b; 
            dsDatLich.remove(node);
            return true;
        }
    }
    return false;
}

int AdminController::validateAndSaveBooking(string phone, string idMayStr, string date, string hStr, string mStr, string durationStr, string pass, int currentTotalDays, int selectedBookingId, string thoiGianLog) {
    if (phone.empty() || idMayStr.empty() || date.empty() || hStr.empty() || mStr.empty() || durationStr.empty() || pass.empty()) return -1;
    if (!isValidPhoneNumber(phone)) return -2;
    if (date.length() != 10 || date[2] != '/' || date[5] != '/') return -3;
    
    try {
        int d = stoi(date.substr(0, 2)), m = stoi(date.substr(3, 2)), y = stoi(date.substr(6, 4));
        int idMay = stoi(idMayStr), gio = stoi(hStr), phut = stoi(mStr), thoiLuong = stoi(durationStr);
        
        if (thoiLuong < 60) return -14; 
        if (phut < 0 || phut > 59) return -7;

        int newStart = gio * 60 + phut;
        int newEnd = newStart + thoiLuong;
        
        for (Node<DatLich*>* node = dsDatLich.getHead(); node != nullptr; node = node->next) {
            DatLich* b = node->data;
            if (b->getId() != selectedBookingId && b->getTrangThai() != 2) {
                if (b->getIdMay() == idMay && b->getNgayDat() == date) {
                    int bStart = b->getGioBatDau() * 60 + b->getPhutBatDau();
                    int bEnd = bStart + b->getThoiLuong();
                    int buffer = 15;
                    if (newStart < bEnd + buffer && newEnd + buffer > bStart) {
                        return -15;
                    }
                }
            }
        }

        User* targetUser = findUserByPhone(phone);
        if (targetUser != nullptr && targetUser->getRoleId() == 1) return 0;
        if (targetUser != nullptr && targetUser->getStatus() == 0) return -16;
        if (targetUser != nullptr && targetUser->getPassword() != pass) return -8; 

        Client* cUser = dynamic_cast<Client*>(targetUser);

        DatLich* existingBooking = nullptr;
        if (selectedBookingId != -1) {
            for (Node<DatLich*>* node = dsDatLich.getHead(); node != nullptr; node = node->next) {
                if (node->data->getId() == selectedBookingId) { existingBooking = node->data; break; }
            }
        }

        if (existingBooking != nullptr) {
            if (existingBooking->getTrangThai() == 2) return -11; 
            if (existingBooking->getTrangThai() == 1) { 
                if (idMay != existingBooking->getIdMay() || date != existingBooking->getNgayDat() || gio != existingBooking->getGioBatDau() || phut != existingBooking->getPhutBatDau()) return -10; 
                
                double extraTien = ((thoiLuong - existingBooking->getThoiLuong()) / 60.0) * 20000.0;
                
                if (extraTien < 0) return -17; 
                
                if (gio * 60 + phut + thoiLuong > 22 * 60) return -13;
                if (extraTien > 0 && cUser != nullptr) { 
                    if (cUser->getSoDu() + extraTien > 10000000) return -12;
                    cUser->napTien(extraTien);
                    if (!thoiGianLog.empty()) {
                        int phutMuaThem = thoiLuong - existingBooking->getThoiLuong();
                        string chiTiet = "Gia_Han_Booking_May_" + to_string(idMay);
                        FileManager::logDoanhThu(thoiGianLog, "BOK", cUser->getId(), chiTiet, phutMuaThem, extraTien);
                    }
                }
                existingBooking->updateLich(existingBooking->getIdMay(), existingBooking->getNgayDat(), existingBooking->getGioBatDau(), existingBooking->getPhutBatDau(), thoiLuong);
                return 1; 
            }
        }

        if (m < 1 || m > 12) return -5;
        int maxDays = 31;
        if (m == 4 || m == 6 || m == 9 || m == 11) maxDays = 30;
        else if (m == 2) maxDays = ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0)) ? 29 : 28;
        if (d < 1 || d > maxDays) return -5;

        if (gio < 8 || gio >= 22) return -9; 
        if (gio * 60 + phut + thoiLuong > 22 * 60) return -13;
        MayTram* targetM = findMachineById(idMay, true);
        if (targetM == nullptr || targetM->getLoaiMay() != 2) return -4;
        if (targetM->getStatus() == 0) return -18;

        int bookTotalDays = tinhTongSoNgay(d, m, y);

        if (bookTotalDays < currentTotalDays + 1 || bookTotalDays > currentTotalDays + 7) return -6;

        if (existingBooking != nullptr) {
            double extraTien = ((thoiLuong - existingBooking->getThoiLuong()) / 60.0) * 20000.0;
            if (extraTien > 0 && cUser != nullptr) {
                if (cUser->getSoDu() + extraTien > 10000000) return -12;
                cUser->napTien(extraTien);
                if (!thoiGianLog.empty()) {
                    int phutMuaThem = thoiLuong - existingBooking->getThoiLuong();
                    string chiTiet = "Sua_Don_Booking_May_" + to_string(idMay);
                    FileManager::logDoanhThu(thoiGianLog, "BOK", cUser->getId(), chiTiet, phutMuaThem, extraTien);
                }
            }
            existingBooking->updateLich(idMay, date, gio, phut, thoiLuong); 
        } else {
            double tienNap = (thoiLuong / 60.0) * 20000.0;
            double soDuHienTai = (cUser != nullptr) ? cUser->getSoDu() : 0.0;
            if (soDuHienTai + tienNap > 10000000) return -12;

            if (cUser == nullptr) {
                int newClientId = 1;
                if (dsTaiKhoan.getSize() > 0) newClientId = dsTaiKhoan.getTail()->data->getId() + 1;
                cUser = new Client(newClientId, phone, pass, 0, 1);
                dsTaiKhoan.addTail(cUser);
                userByPhone.insertOrUpdate(phone, cUser);
                userById.insertOrUpdate(newClientId, cUser);
            }

            cUser->napTien(tienNap);
            int newId = 1;
            if (dsDatLich.getSize() > 0) newId = dsDatLich.getTail()->data->getId() + 1;
            int uId = cUser->getId();
            dsDatLich.addTail(new DatLich(newId, uId, idMay, date, gio, phut, thoiLuong, 0));
            if (!thoiGianLog.empty()) {
                double donGiaPhut = 20000.0 / 60.0;
                double tongTien = thoiLuong * donGiaPhut;
                string chiTiet = "Thanh_Toan_Booking_May_" + to_string(idMay);
                FileManager::logDoanhThu(thoiGianLog, "BOK", uId, chiTiet, thoiLuong, tongTien);
            }
        }
        return 1; 
    } catch (...) { return 0; }
}

Vector<string> AdminController::updateBookingLogics(int vDay, int vMonth, int vYear, int vHour, int vMinute) {
    Vector<string> kickedUsers;
    int currMinsTotal = vHour * 60 + vMinute;
    
    int currentTotalDays = tinhTongSoNgay(vDay, vMonth, vYear);
    
    for (Node<DatLich*>* node = dsDatLich.getHead(); node != nullptr; node = node->next) {
        DatLich* b = node->data;
        MayTram* m = findMachineById(b->getIdMay()); 
        if (!m) continue;

        string dateStr = b->getNgayDat();
        int bD = 0, bM = 0, bY = 0;
        if (dateStr.length() == 10) {
            bD = stoi(dateStr.substr(0, 2));
            bM = stoi(dateStr.substr(3, 2));
            bY = stoi(dateStr.substr(6, 4));
        }
        int bookTotalDays = tinhTongSoNgay(bD, bM, bY);
        
        if (bookTotalDays < currentTotalDays) {
            if (b->getTrangThai() != 2) {
                if (m->getCurrentClient() != nullptr && m->getCurrentClient()->getId() == b->getUserId()) {
                    kickedUsers.push_back(m->getCurrentClient()->getUsername());
                    m->freeMachine(); 
                    m->setTrangThai(0); 
                }
                b->setTrangThai(2);
            }
        }
        else if (bookTotalDays == currentTotalDays) {
            int bookMins = b->getGioBatDau() * 60 + b->getPhutBatDau();
            
            if (currMinsTotal < bookMins) {
                b->setTrangThai(0); 
                if (currMinsTotal >= bookMins - 15) {
                    if ((m->getTrangThai() == 1 || m->getTrangThai() == 3) && 
                        (m->getCurrentClient() == nullptr || m->getCurrentClient()->getId() != b->getUserId())) {
                        
                        if (m->getCurrentClient() != nullptr) {
                            kickedUsers.push_back(m->getCurrentClient()->getUsername());
                        }
                        m->freeMachine(); 
                        m->setTrangThai(2); 
                    } 
                    else if (m->getTrangThai() == 0) {
                        m->setTrangThai(4); 
                    }
                }
            }
            else if (currMinsTotal >= bookMins && currMinsTotal < bookMins + b->getThoiLuong()) {
                b->setTrangThai(1); 
                Client* cUser = findClientById(b->getUserId());
                if (cUser != nullptr) {
                    if ((m->getTrangThai() == 1 || m->getTrangThai() == 3) && 
                        (m->getCurrentClient() == nullptr || m->getCurrentClient()->getId() != b->getUserId())) {
                        if (m->getCurrentClient() != nullptr) kickedUsers.push_back(m->getCurrentClient()->getUsername());
                        m->freeMachine();
                        m->setTrangThai(2); 
                    }
                    if (m->getTrangThai() == 0 || m->getTrangThai() == 4 || m->getTrangThai() == 2) {
                        MayTram* oldM = findMachineByUsername(cUser->getUsername()); 
                        if (oldM && oldM->getId() != m->getId()) {
                            oldM->freeMachine();
                            oldM->setTrangThai(0);
                        }
                        m->assignClient(cUser);
                        m->setTrangThai(1); 
                    }
                }
            }
            else {
                if (b->getTrangThai() == 1) { 
                    if (m->getCurrentClient() != nullptr && m->getCurrentClient()->getId() == b->getUserId()) {
                        kickedUsers.push_back(m->getCurrentClient()->getUsername());
                        m->freeMachine(); 
                        m->setTrangThai(2); 
                    }
                }
                b->setTrangThai(2); 
            }
        }
    }
    return kickedUsers;
}

Vector<string> AdminController::addVirtualMinutes(int mins, int& vDay, int& vMonth, int& vYear, int& vHour, int& vMinute, bool isHappyHourActive) {
    Vector<string> kickedUsers;
    int skipSeconds = mins * 60;    
    
    for (Node<MayTram*>* p = dsMay.getHead(); p != nullptr; p = p->next) {
        MayTram* m = p->data;
        if (m->getStatus() == 0) continue;
        if (m->getTrangThai() == 1 && m->getCurrentClient() != nullptr) {
            string u = m->getCurrentClient()->getUsername();
            double rRate = ClientController::getTickRate(m->getLoaiMay(), isHappyHourActive);
            double amount = rRate * skipSeconds;
            if (mins > 0) {
                Client* cUser = findClientByPhone(u);
                bool ok = (cUser != nullptr) ? cUser->truTien(amount) : false;
                if (!ok) {
                    kickedUsers.push_back(u); 
                    m->freeMachine();
                    m->setTrangThai(2); 
                }
            }
        }
    }
    
    if (mins > 0) {
        vMinute += mins;
        while (vMinute >= 60) { vMinute -= 60; vHour++; }
        while (vHour >= 24) { 
            vHour -= 24; vDay++; 
            int maxDays = 31;
            if (vMonth == 4 || vMonth == 6 || vMonth == 9 || vMonth == 11) maxDays = 30;
            else if (vMonth == 2) maxDays = ((vYear % 4 == 0 && vYear % 100 != 0) || (vYear % 400 == 0)) ? 29 : 28;
            if(vDay > maxDays){ vDay = 1; vMonth++; } 
            if(vMonth > 12){ vMonth = 1; vYear++; } 
        }
    } else {
        vMinute += mins;
        while (vMinute < 0) { vMinute += 60; vHour--; }
        while (vHour < 0) { 
            vHour += 24; vDay--; 
            if(vDay < 1){ 
                vMonth--; 
                if(vMonth < 1){ vMonth = 12; vYear--; } 
                int maxDays = 31;
                if (vMonth == 4 || vMonth == 6 || vMonth == 9 || vMonth == 11) maxDays = 30;
                else if (vMonth == 2) maxDays = ((vYear % 4 == 0 && vYear % 100 != 0) || (vYear % 400 == 0)) ? 29 : 28;
                vDay = maxDays;
            } 
        }
    }
    
    if (vHour < 8 || vHour >= 22 || mins >= 1440) {
        for (Node<MayTram*>* p = dsMay.getHead(); p != nullptr; p = p->next) {
            MayTram* m = p->data;
            if (m->getTrangThai() != 0) { 
                if (m->getCurrentClient() != nullptr) {
                    kickedUsers.push_back(m->getCurrentClient()->getUsername()); 
                    m->freeMachine();
                }
                m->setTrangThai(0); 
            }
        }
    }
    
    Vector<string> bookingKicked = updateBookingLogics(vDay, vMonth, vYear, vHour, vMinute);
    for (int i = 0; i < bookingKicked.size(); i++) {
        if (!kickedUsers.contains(bookingKicked[i])) {
            kickedUsers.push_back(bookingKicked[i]);
        }
    }
    if (mins > 0 || (vHour < 8 || vHour >= 22)) {
        FileManager::saveTaiKhoan("Data/TaiKhoan.txt", dsTaiKhoan);
        FileManager::saveGrid("Data/MayTram.txt", dsMay);
        FileManager::saveBookings("Data/Booking.txt", dsDatLich);
    }
    return kickedUsers;
}
void AdminController::thanhToanBill(Queue<Order*>& q, DoublyLinkedList<MonAn*>& dsMon, int userId, string thoiGianBill, string thoiGianLog) {
    bool allPaid = true;
    for (Node<Order*>* p = q.getFront(); p != nullptr; p = p->next) {
        if (p->data->getUserId() == userId && p->data->getThoiGian() == thoiGianBill) {
            if (p->data->getPaid() == 0) allPaid = false;
        }
    }

    int newState = allPaid ? 0 : 1;

    if (newState == 1) {
        for (Node<Order*>* p = q.getFront(); p != nullptr; p = p->next) {
            if (p->data->getUserId() == userId && p->data->getThoiGian() == thoiGianBill && p->data->getPaid() == 0) {
                p->data->setPaid(1);

                string tenMon = p->data->getTenMon().empty() ? "Unknown" : p->data->getTenMon();
                double thanhTienGoc = p->data->getDonGia() * p->data->getSoLuong();

                GiaHoaDon* boTinh = (p->data->getVoucherUsed() == 1)
                    ? static_cast<GiaHoaDon*>(new GiaHoaDonVoucher10())
                    : static_cast<GiaHoaDon*>(new GiaHoaDonGoc());
                double thucTra = boTinh->tinhTongCong(thanhTienGoc);
                delete boTinh;

                FileManager::logDoanhThu(thoiGianLog, "FNB", userId, tenMon, p->data->getSoLuong(), thucTra);
            }
        }
    }
    else {
        for (Node<Order*>* p = q.getFront(); p != nullptr; p = p->next) {
            if (p->data->getUserId() == userId && p->data->getThoiGian() == thoiGianBill) {
                p->data->setPaid(0);
            }
        }
    }
}

void AdminController::giaoHangBill(Queue<Order*>& q, int userId, string thoiGian) {
    bool allDelivered = true;
    for (Node<Order*>* p = q.getFront(); p != nullptr; p = p->next) {
        if (p->data->getUserId() == userId && p->data->getThoiGian() == thoiGian) {
            if (p->data->getStatus() == 0) allDelivered = false;
        }
    }
    int newState = allDelivered ? 0 : 1; 
    for (Node<Order*>* p = q.getFront(); p != nullptr; p = p->next) {
        if (p->data->getUserId() == userId && p->data->getThoiGian() == thoiGian) {
            p->data->setStatus(newState);
        }
    }
}

int AdminController::deleteBill(Queue<Order*>& q, int userId, string thoiGian) {
    for (Node<Order*>* p = q.getFront(); p != nullptr; p = p->next) {
        if (p->data->getUserId() == userId && p->data->getThoiGian() == thoiGian) {
            if (p->data->getPaid() == 1) return -1; 
            if (p->data->getStatus() == 1) return -2;
        }
    }
    Queue<Order*> temp;
    while (!q.isEmpty()) {
        Order* o = q.dequeue();
        if (o->getUserId() == userId && o->getThoiGian() == thoiGian) { delete o; } 
        else { temp.enqueue(o); }
    }
    while (!temp.isEmpty()) q.enqueue(temp.dequeue());
    return 1;
}

int AdminController::updateOrderQuantity(Queue<Order*>& q, int orderId, int newQty) {
    for (Node<Order*>* p = q.getFront(); p != nullptr; p = p->next) {
        if (p->data->getId() == orderId) {
            if (p->data->getPaid() == 1) return -1; 
            if (p->data->getStatus() == 1) return -2;
            p->data->setSoLuong(newQty);
            return 1;
        }
    }
    return 0; 
}

int AdminController::deleteOrder(Queue<Order*>& q, int orderId) {
    for (Node<Order*>* p = q.getFront(); p != nullptr; p = p->next) {
        if (p->data->getId() == orderId) {
            if (p->data->getPaid() == 1) return -1;
            if (p->data->getStatus() == 1) return -2;
        }
    }
    Queue<Order*> temp;
    bool found = false;
    while (!q.isEmpty()) {
        Order* o = q.dequeue();
        if (o->getId() == orderId) { delete o; found = true; }
        else { temp.enqueue(o); }
    }
    while (!temp.isEmpty()) q.enqueue(temp.dequeue());
    return found ? 1 : 0;
}

Vector<HoaDonDTO> AdminController::getDanhSachHoaDon(Queue<Order*>& ordersQueue) {
    Vector<HoaDonDTO> bills;
    HashTable<string, int> billIndexMap(101);

    for (Node<Order*>* p = ordersQueue.getFront(); p != nullptr; p = p->next) {
        Order* o = p->data;
        double tienMon = o->getDonGia() * o->getSoLuong();
        string key = to_string(o->getUserId()) + "_" + o->getThoiGian();
        int* idxPtr = billIndexMap.search(key);

        if (idxPtr != nullptr) {
            int k = *idxPtr;
            bills[k].thanhTien += tienMon;
            if (o->getVoucherUsed() == 1) bills[k].coVoucher = 1;
            if (o->getStatus() == 0) bills[k].trangThai = 0;
            if (o->getPaid() == 0) bills[k].thanhToan = 0;
        } else {
            HoaDonDTO b(o->getUserId(), o->getThoiGian(), o->getMachineId(), tienMon, 0, tienMon, o->getStatus(), o->getPaid(), o->getVoucherUsed());
            bills.push_back(b);
            billIndexMap.insertOrUpdate(key, bills.size() - 1);
        }
    }

    for (int k = 0; k < bills.size(); k++) {
        GiaHoaDon* boTinh = (bills[k].coVoucher == 1)
            ? static_cast<GiaHoaDon*>(new GiaHoaDonVoucher10())
            : static_cast<GiaHoaDon*>(new GiaHoaDonGoc());
        bills[k].giamGia = boTinh->tinhGiamGia(bills[k].thanhTien);
        bills[k].tongTien = boTinh->tinhTongCong(bills[k].thanhTien);
        delete boTinh;
    }
    return bills;
}

int AdminController::tinhTongSoNgay(int d, int m, int y) const {
    int prevY = y - 1;
    int leapDays = prevY / 4 - prevY / 100 + prevY / 400;
    int total = y * 365 + leapDays + d;
    int mDays[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    if ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0)) mDays[2] = 29;
    for (int i = 1; i < m; i++) total += mDays[i];
    return total;
}

void AdminController::layKhoangTuanTongKet(int vDay, int vMonth, int vYear, int vHour, int& startDays, int& endDays, int& tuanTrongThang, int& thangHienThi) const {
    int mocThuHaiGoc = tinhTongSoNgay(16, 11, 2026);
    int ngayHienTai = tinhTongSoNgay(vDay, vMonth, vYear);
    int diff = ngayHienTai - mocThuHaiGoc;

    int tuanTongKet = -1;
    if (diff >= 7) {
        tuanTongKet = (diff / 7) - 1;
        if (diff % 7 == 6 && vHour >= 22) {
            tuanTongKet = diff / 7;
        }
    } else if (diff == 6 && vHour >= 22) {
        tuanTongKet = 0;
    }

    if (tuanTongKet < 0) {
        startDays = -1;
        endDays = -1;
        tuanTrongThang = 3;
        thangHienThi = 11;
        return;
    }

    startDays = mocThuHaiGoc + tuanTongKet * 7;
    endDays = startDays + 6;

    int d = 16, m = 11, y = 2026;
    int addDays = tuanTongKet * 7;
    while (addDays > 0) {
        int maxDays = 31;
        if (m == 4 || m == 6 || m == 9 || m == 11) maxDays = 30;
        else if (m == 2) maxDays = ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0)) ? 29 : 28;
        d++;
        if (d > maxDays) { d = 1; m++; if (m > 12) { m = 1; y++; } }
        addDays--;
    }

    tuanTrongThang = (d - 1) / 7 + 1;
    if (tuanTrongThang > 4) tuanTrongThang = 4;
    thangHienThi = m;
}

string AdminController::layTieuDeBXH(int vDay, int vMonth, int vYear, int vHour) const {
    int startDays = -1, endDays = -1, tuan = 3, thang = 11;
    layKhoangTuanTongKet(vDay, vMonth, vYear, vHour, startDays, endDays, tuan, thang);
    return "BẢNG XẾP HẠNG TUẦN " + to_string(tuan) + " THÁNG " + to_string(thang);
}

static bool soSanhHang(const HangXepHang& a, const HangXepHang& b) {
    if (a.getTongDoanhThu() != b.getTongDoanhThu()) {
        return a.getTongDoanhThu() > b.getTongDoanhThu();
    }
    return a.getMocDatCuoi() < b.getMocDatCuoi();
}

Vector<HangXepHang> AdminController::tinhChiTieuTuan(int vDay, int vMonth, int vYear, int vHour) {
    Vector<HangXepHang> danhSach;
    int startDays = -1, endDays = -1, tuan = 0, thang = 0;
    layKhoangTuanTongKet(vDay, vMonth, vYear, vHour, startDays, endDays, tuan, thang);
    if (startDays == -1) return danhSach;

    Vector<GiaoDichDoanhThu> dsLog;
    FileManager::loadDoanhThu("Data/DoanhThu.txt", dsLog);

    HashTable<int, HangXepHang> spendMap(101);
    for (int i = 0; i < dsLog.size(); i++) {
        if (dsLog[i].getThanhTien() <= 0) continue;
        string tg = dsLog[i].getThoiGian();
        if (tg.length() < 8) continue;

        try {
            int ly = stoi(tg.substr(0, 4));
            int lm = stoi(tg.substr(4, 2));
            int ld = stoi(tg.substr(6, 2));
            int logDays = tinhTongSoNgay(ld, lm, ly);
            if (logDays >= startDays && logDays <= endDays) {
                int uId = dsLog[i].getUserId();
                User** uPtr = userById.search(uId);
                if (uPtr == nullptr || (*uPtr)->getRoleId() != 2 || (*uPtr)->getStatus() != 1) {
                    continue;
                }

                HangXepHang* existing = spendMap.search(uId);
                if (existing == nullptr) {
                    spendMap.insertOrUpdate(uId, HangXepHang(0, uId, (*uPtr)->getUsername(), dsLog[i].getThanhTien(), dsLog[i].getThuTuLog()));
                } else {
                    existing->setTongDoanhThu(existing->getTongDoanhThu() + dsLog[i].getThanhTien());
                    existing->setMocDatCuoi(dsLog[i].getThuTuLog());
                }
            }
        } catch (...) {}
    }

    spendMap.getAllValues(danhSach);
    return danhSach;
}

Vector<HangXepHang> AdminController::layTop5TuDanhSach(const Vector<HangXepHang>& dsChiTieu) const {
    Vector<HangXepHang> top5;
    MaxHeap<HangXepHang> heap(soSanhHang);
    heap.buildHeap(dsChiTieu);

    int rank = 1;
    while (!heap.isEmpty() && top5.size() < 5) {
        HangXepHang item = heap.extractMax();
        item.setHang(rank++);
        top5.push_back(item);
    }
    return top5;
}

int AdminController::layHangTuDanhSach(int userId, const Vector<HangXepHang>& dsChiTieu, double& doanhThuTuan) const {
    doanhThuTuan = 0;
    int targetIdx = -1;
    for (int i = 0; i < dsChiTieu.size(); i++) {
        if (dsChiTieu[i].getUserId() == userId) {
            targetIdx = i;
            break;
        }
    }
    if (targetIdx == -1) return -1;

    const HangXepHang& current = dsChiTieu[targetIdx];
    doanhThuTuan = current.getTongDoanhThu();

    int countHigher = 0;
    for (int i = 0; i < dsChiTieu.size(); i++) {
        if (i != targetIdx && soSanhHang(dsChiTieu[i], current)) {
            countHigher++;
        }
    }
    return countHigher + 1;
}

Vector<HangXepHang> AdminController::thongKeXepHangTuan(int vDay, int vMonth, int vYear, int vHour) {
    Vector<HangXepHang> dsChiTieu = tinhChiTieuTuan(vDay, vMonth, vYear, vHour);
    MaxHeap<HangXepHang> heap(soSanhHang);
    heap.buildHeap(dsChiTieu);

    Vector<HangXepHang> kq;
    int rank = 1;
    while (!heap.isEmpty()) {
        HangXepHang item = heap.extractMax();
        item.setHang(rank++);
        kq.push_back(item);
    }
    return kq;
}

Vector<HangXepHang> AdminController::layTop5BXH(int vDay, int vMonth, int vYear, int vHour) {
    Vector<HangXepHang> dsChiTieu = tinhChiTieuTuan(vDay, vMonth, vYear, vHour);
    return layTop5TuDanhSach(dsChiTieu);
}

int AdminController::layHangHienTaiCuaKhach(int userId, int vDay, int vMonth, int vYear, int vHour, double& doanhThuTuan) {
    Vector<HangXepHang> dsChiTieu = tinhChiTieuTuan(vDay, vMonth, vYear, vHour);
    return layHangTuDanhSach(userId, dsChiTieu, doanhThuTuan);
}

int AdminController::layHangHienTaiCuaKhach(int userId, int vDay, int vMonth, int vYear, int vHour, double& doanhThuTuan) {
    doanhThuTuan = 0;
    Vector<HangXepHang> tatCa = thongKeXepHangTuan(vDay, vMonth, vYear, vHour);
    for (int i = 0; i < tatCa.size(); i++) {
        if (tatCa[i].getUserId() == userId) {
            doanhThuTuan = tatCa[i].getTongDoanhThu();
            return tatCa[i].getHang();
        }
    }
    return -1;
}

string AdminController::dinhDangSDT(const string& phone, bool hienDayDu) const {
    if (hienDayDu) return phone;
    if (phone.length() >= 7) {
        return phone.substr(0, 4) + "***" + phone.substr(phone.length() - 3);
    }
    return phone;
}

bool AdminController::daDungVoucherTrongTuan(int userId, Queue<Order*>& ordersQueue, int vDay, int vMonth, int vYear, int vHour) const {
    int startDays = -1, endDays = -1, tuan = 0, thang = 0;
    layKhoangTuanTongKet(vDay, vMonth, vYear, vHour, startDays, endDays, tuan, thang);
    if (startDays == -1) return false;

    int hieuLucTu = endDays;
    int hieuLucDen = endDays + 7;

    for (Node<Order*>* p = ordersQueue.getFront(); p != nullptr; p = p->next) {
        Order* o = p->data;
        if (o->getUserId() == userId && o->getVoucherUsed() == 1) {
            string tg = o->getThoiGian();
            if (tg.length() >= 18) {
                try {
                    string datePart = tg.substr(tg.length() - 10);
                    int od = stoi(datePart.substr(0, 2));
                    int om = stoi(datePart.substr(3, 2));
                    int oy = stoi(datePart.substr(6, 4));
                    int orderDays = tinhTongSoNgay(od, om, oy);
                    if (orderDays >= hieuLucTu && orderDays <= hieuLucDen) {
                        return true;
                    }
                } catch (...) {}
            }
        }
    }
    return false;
}

Voucher AdminController::layThongTinVoucherCuaKhach(int userId, Queue<Order*>& ordersQueue, int vDay, int vMonth, int vYear, int vHour) {
    int startDays = -1, endDays = -1, tuan = 0, thang = 0;
    layKhoangTuanTongKet(vDay, vMonth, vYear, vHour, startDays, endDays, tuan, thang);
    if (startDays == -1) return Voucher(userId, 0.1, -1, -1, true);

    bool inTop5 = false;
    Vector<HangXepHang> top5 = layTop5BXH(vDay, vMonth, vYear, vHour);
    for (int i = 0; i < top5.size(); i++) {
        if (top5[i].getUserId() == userId) {
            inTop5 = true;
            break;
        }
    }
    if (!inTop5) return Voucher(userId, 0.1, -1, -1, true);

    bool daDung = daDungVoucherTrongTuan(userId, ordersQueue, vDay, vMonth, vYear, vHour);
    return Voucher(userId, 0.1, endDays, endDays + 7, daDung);
}

bool AdminController::coTheDungVoucher(int userId, Queue<Order*>& ordersQueue, int vDay, int vMonth, int vYear, int vHour) {
    Voucher vc = layThongTinVoucherCuaKhach(userId, ordersQueue, vDay, vMonth, vYear, vHour);
    int ngayHienTai = tinhTongSoNgay(vDay, vMonth, vYear);
    return vc.conHieuLuc(ngayHienTai);
}

string AdminController::formatMocDoanhThu(string goc, int mode) const {
    if (goc.empty()) return "";
    try {
        if (mode == 0 && goc.length() >= 8) { 
            return goc.substr(6, 2) + "/" + goc.substr(4, 2) + "/" + goc.substr(0, 4);
        } else if (mode == 1 && goc.length() >= 7) { 
            return "Tuần " + goc.substr(6, 1) + " - " + goc.substr(4, 2) + "/" + goc.substr(0, 4);
        } else if (mode == 2 && goc.length() >= 6) {
            return "Tháng " + goc.substr(4, 2) + "/" + goc.substr(0, 4);
        } else if (mode == 3 && goc.length() >= 4) { 
            return "Năm " + goc.substr(0, 4);
        }
    } catch (...) {}
    return goc;
}

Vector<PhieuDoanhThu> AdminController::layDanhSachMocDoanhThu(int mode) {
    AVLTree<string, PhieuDoanhThu> treeMoc;
    Vector<GiaoDichDoanhThu> dsLog;
    FileManager::loadDoanhThu("Data/DoanhThu.txt", dsLog);

    for (int i = 0; i < dsLog.size(); i++) {
        string tg = dsLog[i].getThoiGian();
        if (tg.length() >= 8) {
            string key = "";
            if (mode == 0) key = tg.substr(0, 8);
            else if (mode == 1) {
                int d = stoi(tg.substr(6, 2));
                int w = (d <= 7) ? 1 : ((d <= 14) ? 2 : ((d <= 21) ? 3 : 4));
                key = tg.substr(0, 6) + to_string(w);
            }
            else if (mode == 2) key = tg.substr(0, 6);
            else if (mode == 3) key = tg.substr(0, 4);

            if (treeMoc.search(key) == nullptr) {
                treeMoc.insertOrUpdate(key, PhieuDoanhThu(key, formatMocDoanhThu(key, mode)));
            }
        }
    }

    Vector<PhieuDoanhThu> kq;
    treeMoc.reverseInorder(kq);
    return kq;
}

DoanhThuTongHop AdminController::thongKeDoanhThuChiTiet(string mocGoc, int mode) {
    DoanhThuTongHop kq;
    kq.tongKet.tieuDeGoc = mocGoc;
    kq.tongKet.tieuDeHienThi = formatMocDoanhThu(mocGoc, mode);

    Vector<GiaoDichDoanhThu> dsLog;
    FileManager::loadDoanhThu("Data/DoanhThu.txt", dsLog);

    AVLTree<string, PhieuDoanhThu> treeChiTiet;

    for (int i = 0; i < dsLog.size(); i++) {
        string tg = dsLog[i].getThoiGian();
        if (tg.length() < 8) continue;

        string keyLog = "";
        if (mode == 0) keyLog = tg.substr(0, 8);
        else if (mode == 1) {
            int d = stoi(tg.substr(6, 2));
            int w = (d <= 7) ? 1 : ((d <= 14) ? 2 : ((d <= 21) ? 3 : 4));
            keyLog = tg.substr(0, 6) + to_string(w);
        }
        else if (mode == 2) keyLog = tg.substr(0, 6);
        else if (mode == 3) keyLog = tg.substr(0, 4);

        if (keyLog == mocGoc) {
            string loai = dsLog[i].getLoai();
            double tien = dsLog[i].getThanhTien();

            if (loai == "NAP") kq.tongKet.tongNap += tien;
            else if (loai == "BOK") kq.tongKet.tongBooking += tien;
            else if (loai == "FNB") kq.tongKet.tongFnB += tien;

            string childKey = "", childTitle = "";
            if (mode == 0) {
                childKey = tg + "_" + loai;
                childTitle = tg.length() >= 13 ? (tg.substr(9, 2) + ":" + tg.substr(11, 2) + " - " + loai) : loai;
            }
            else if (mode == 1) {
                childKey = tg.substr(0, 8);
                childTitle = formatMocDoanhThu(childKey, 0);
            }
            else if (mode == 2) {
                int d = stoi(tg.substr(6, 2));
                int w = (d <= 7) ? 1 : ((d <= 14) ? 2 : ((d <= 21) ? 3 : 4));
                childKey = tg.substr(0, 6) + to_string(w);
                childTitle = formatMocDoanhThu(childKey, 1);
            }
            else if (mode == 3) {
                childKey = tg.substr(0, 6);
                childTitle = formatMocDoanhThu(childKey, 2);
            }

            PhieuDoanhThu* existing = treeChiTiet.search(childKey);
            if (existing == nullptr) {
                PhieuDoanhThu p(childKey, childTitle);
                if (loai == "NAP") p.tongNap += tien;
                else if (loai == "BOK") p.tongBooking += tien;
                else if (loai == "FNB") p.tongFnB += tien;
                treeChiTiet.insertOrUpdate(childKey, p);
            } else {
                if (loai == "NAP") existing->tongNap += tien;
                else if (loai == "BOK") existing->tongBooking += tien;
                else if (loai == "FNB") existing->tongFnB += tien;
            }
        }
    }

    treeChiTiet.reverseInorder(kq.chiTiet);
    return kq;
}

string AdminController::getUsernameById(int userId) {
    User** found = userById.search(userId);
    return (found != nullptr) ? (*found)->getUsername() : "";
}

int AdminController::getUserIdByUsername(const string& username) {
    User* u = findUserByPhone(username);
    return (u != nullptr) ? u->getId() : -1;
}

Vector<User*> AdminController::layDanhSachKhachRanh() {
    Vector<User*> kq;
    for (Node<User*>* p = dsTaiKhoan.getHead(); p != nullptr; p = p->next) {
        if (p->data->getRoleId() != 1 && p->data->getStatus() == 1) {
            if (findMachineByUsername(p->data->getUsername()) == nullptr) {
                kq.push_back(p->data);
            }
        }
    }
    return kq;
}

Vector<string> AdminController::layCacMocThoiGianBill(int userId, Queue<Order*>& ordersQueue) {
    Vector<string> bills;
    for (Node<Order*>* o = ordersQueue.getFront(); o != nullptr; o = o->next) {
        if (o->data->getUserId() == userId) {
            string tg = o->data->getThoiGian();
            if (!bills.contains(tg)) bills.push_back(tg);
        }
    }
    return bills;
}

int AdminController::addMayTram(int loaiMay) {
    if (loaiMay < 0 || loaiMay > 2) return -1;
    int maxId = 0;
    for (Node<MayTram*>* p = dsMay.getHead(); p != nullptr; p = p->next) {
        if (p->data->getId() > maxId) maxId = p->data->getId();
    }
    MayTram* m = new MayTram(maxId + 1, loaiMay, 0);
    dsMay.addTail(m);
    machineById.insertOrUpdate(m->getId(), m);
    return m->getId();
}

int AdminController::deleteMayTram(int idMay) {
    MayTram* target = findMachineById(idMay);
    if (target == nullptr) return -1;
    if (target->getTrangThai() != 0) return -2;

    for (Node<DatLich*>* b = dsDatLich.getHead(); b != nullptr; b = b->next) {
        if (b->data->getIdMay() == idMay && (b->data->getTrangThai() == 0 || b->data->getTrangThai() == 1)) {
            return -3;
        }
    }

    target->setStatus(0);
    return 1;
}

int AdminController::restoreMayTram(int idMay) {
    MayTram* target = findMachineById(idMay, true);
    if (target != nullptr && target->getStatus() == 0) {
        target->setStatus(1);
        target->setTrangThai(0);
        return 1;
    }
    return -1;
}

Vector<MayTram*> AdminController::layDanhSachMayHoatDong() {
    Vector<MayTram*> all;
    machineById.inorder(all);
    Vector<MayTram*> res;
    for (int i = 0; i < all.size(); i++) {
        if (all[i]->getStatus() == 1) res.push_back(all[i]);
    }
    return res;
}

Vector<MayTram*> AdminController::layDanhSachMayDaXoa() {
    Vector<MayTram*> res;
    for (Node<MayTram*>* p = dsMay.getHead(); p != nullptr; p = p->next) {
        if (p->data->getStatus() == 0) res.push_back(p->data);
    }
    return res;
}

Vector<User*> AdminController::layDanhSachTaiKhoanHoatDong() {
    Vector<User*> kq;
    for (Node<User*>* p = dsTaiKhoan.getHead(); p != nullptr; p = p->next) {
        if (p->data->getStatus() == 1) {
            kq.push_back(p->data);
        }
    }
    return kq;
}