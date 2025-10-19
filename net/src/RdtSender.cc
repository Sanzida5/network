#include <omnetpp.h>
#include "helpers.h"
using namespace omnetpp;

class RdtSender : public cSimpleModule {
  private:
    int addr = 1;
    int peerAddr = 2;
    int seq = 0;                // 0/1
    int nextToSend = 0;         // packet index
    int numPackets = 10;
    int payloadBytes = 1000;
    simtime_t timeout = 1.0;    // RTO
    cMessage *timer = nullptr;  // self-message for timeout
    bool waiting = false;

    // stats
    int txData = 0;
    int rxAck = 0;
    int retransmissions = 0;

  protected:
    void initialize() override {
        addr         = par("address");
        peerAddr     = par("peerAddr");
        numPackets   = par("numPackets");
        payloadBytes = par("payloadBytes");
        timeout      = SimTime(par("timeout").doubleValue());
        timer = new cMessage("timeout");
        scheduleAt(simTime(), new cMessage("appStart")); // kick off
    }

    void handleMessage(cMessage *msg) override {
        if (msg->isSelfMessage()) {
            if (msg == timer) {
                // TIMER fired: do NOT delete 'timer'; reuse it
                retransmit();
                return; // nothing to delete here
            } else {
                // appStart / appNext self-messages
                trySendNext();
                delete msg; // delete only these
                return;
            }
        }

        // incoming from network
        if (msg->getKind() == RDT_ACK) {
            int ackSeq = msg->par("seq").longValue();
            EV_INFO << "Sender got ACK seq=" << ackSeq << " (expect " << seq << ")\n";
            if (waiting && ackSeq == seq) {
                rxAck++;
                cancelEvent(timer);
                waiting = false;
                seq ^= 1;
                nextToSend++;
                if (nextToSend < numPackets) {
                    scheduleAt(simTime(), new cMessage("appNext"));
                } else {
                    EV_INFO << "Sender done: all " << numPackets << " packets delivered.\n";
                }
            } else {
                EV_WARN << "Duplicate or unexpected ACK ignored.\n";
            }
        } else {
            EV_WARN << "Sender unexpected kind=" << msg->getKind() << "\n";
        }
        delete msg; // delete network messages
    }

    void trySendNext() {
        if (waiting || nextToSend >= numPackets) return;

        auto *m = mk("RDT_DATA", RDT_DATA, addr, peerAddr);
        m->addPar("seq").setLongValue(seq);
        m->addPar("payloadBytes").setLongValue(payloadBytes);
        send(m, "pppOut"); // gate name from NED
        txData++;

        EV_INFO << "Sender DATA idx=" << nextToSend
                << " seq=" << seq << " -> dst " << peerAddr << "\n";

        // arm timer
        scheduleAt(simTime()+timeout, timer);
        waiting = true;
    }

    void retransmit() {
        auto *m = mk("RDT_DATA(RETX)", RDT_DATA, addr, peerAddr);
        m->addPar("seq").setLongValue(seq);
        m->addPar("payloadBytes").setLongValue(payloadBytes);
        send(m, "pppOut");
        retransmissions++;
        txData++;
        EV_WARN << "Sender TIMEOUT -> RETRANSMIT seq=" << seq << "\n";

        // re-arm timer
        scheduleAt(simTime()+timeout, timer);
    }

    void finish() override {
        recordScalar("txData", txData);
        recordScalar("rxAck", rxAck);
        recordScalar("retransmissions", retransmissions);
    }

    ~RdtSender() override {
        if (timer) cancelAndDelete(timer);
    }
};
Define_Module(RdtSender);
