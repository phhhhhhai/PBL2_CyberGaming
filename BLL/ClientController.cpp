#include "ClientController.h"

ClientController::ClientController(DoublyLinkedList<User*>& users, DoublyLinkedList<MayTram*>& machines,
                                   HashTable<string, User*>& phoneIdx)
    : dsTaiKhoan(users), dsMay(machines), userByPhone(phoneIdx) {}

Client* ClientController::findClientByPhone(const string& username) {
    User** found = userByPhone.search(username);
    return (found != nullptr) ? dynamic_cast<Client*>(*found) : nullptr;
}

MayTram* ClientController::findMachineByUsername(const string& username) {
    for (Node<MayTram*>* p = dsMay.getHead(); p != nullptr; p = p->next) {
        if (p->data->getStatus() == 1 &&
            p->data->getCurrentClient() != nullptr &&
            p->data->getCurrentClient()->getUsername() == username) {
            return p->data;
        }
    }
    return nullptr;
}

double ClientController::getTickRate(int loaiMay, bool isHappyHour) {
    GiaMay* boTinhTien = nullptr;
    if (loaiMay == 0) boTinhTien = new GiaStandard();
    else if (loaiMay == 1) boTinhTien = new GiaVIP();
    else if (loaiMay == 2) boTinhTien = new GiaStream();

    double rate = 0;
    if (boTinhTien != nullptr) {
        rate = boTinhTien->tinhTien1Giay(isHappyHour); 
        delete boTinhTien;
    }
    return rate;
}

int ClientController::getAssignedMachine(string username, int& loaiMay) {
    MayTram* m = findMachineByUsername(username);
    if (m) {
        loaiMay = m->getLoaiMay();
        return m->getId();
    }
    return -1;
}

bool ClientController::changePassword(string username, string newPass) {
    Client* c = findClientByPhone(username);
    if (c) {
        if (newPass == c->getPassword()) return false; 
        c->setPassword(newPass);
        return true;
    }
    return false;
}

bool ClientController::processTick(string username, double deductionAmount) {
    Client* c = findClientByPhone(username);
    if (c) return c->truTien(deductionAmount);
    return false;
}

void ClientController::returnMachine(string username) {
    MayTram* m = findMachineByUsername(username);
    if (m) {
        m->freeMachine();
        m->setTrangThai(2);
    }
}

int ClientController::validateLogin(string username, string password, int currentHour, User*& loggedInUser) {
    User** found = userByPhone.search(username);
    if (found == nullptr) return -1;

    User* u = *found;
    if (u->getStatus() == 0) return -1;
    if (u->getPassword() != password) return -2;

    loggedInUser = u;
    if (u->getRoleId() == 1) return 1;

    if (currentHour < 8 || currentHour >= 22) return -3;

    Client* cObj = dynamic_cast<Client*>(u);
    if (cObj != nullptr && cObj->getSoDu() <= 0) return -4;

    MayTram* assignedM = findMachineByUsername(username);
    if (assignedM == nullptr) return -5;
    if (assignedM->getTrangThai() == 3) assignedM->setTrangThai(1);
    return 2;
}

int ClientController::datMon(string username, DoublyLinkedList<CartItem*>& cart, Queue<Order*>& ordersQueue, string thoiGian, bool useVoucher) {
    MayTram* m = findMachineByUsername(username);
    Client* c = findClientByPhone(username);
    if (!m || !c) return -1;

    int nextOrderId = 1;
    for (Node<Order*>* o = ordersQueue.getFront(); o != nullptr; o = o->next) {
        if (o->data->getId() >= nextOrderId) nextOrderId = o->data->getId() + 1;
    }

    int vcFlag = useVoucher ? 1 : 0;
    for (Node<CartItem*>* ci = cart.getHead(); ci != nullptr; ci = ci->next) {
        ordersQueue.enqueue(new Order(nextOrderId++, m->getId(), c->getId(), ci->data->getFoodId(), ci->data->getTenMon(), ci->data->getDonGia(), ci->data->getSoLuong(), 0, 0, thoiGian, vcFlag));
        delete ci->data;
    }
    cart.clear();
    return 1;
}