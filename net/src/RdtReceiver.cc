#include <omnetpp.h>
#include "helpers.h"
using namespace omnetpp;

class RdtReceiver : public cSimpleModule {
  private:
    int addr = 2;
    int expected = 0;    // expected DATA seq (0/1)
    int delivered = 0;   // how many payloads delivered
  protected:
    virtual void initialize() override {
        addr = par("address");
    }

    virtual void handleMessage(cMessage *msg) override {
        if (msg->getKind() == RDT_DATA) {
            int seq = msg->par("seq").longValue();
            long src = SRC(msg);

            if (seq == expected) {
                // accept and deliver to app
                delivered++;
                EV_INFO << "Receiver accepted DATA seq=" << seq << " from " << src
                        << " payload=" << msg->par("payloadBytes").longValue() << "B\n";
                expected ^= 1;
            } else {
                EV_WARN << "Receiver got DUPLICATE DATA seq=" << seq << ", expected="
                        << (expected) << " -> discard but ACK last accepted\n";
            }

            // ACK the last correctly received sequence (i.e., seq just accepted)
            int ackSeq = (expected ^ 1); // last accepted
            auto *ack = mk("RDT_ACK", RDT_ACK, addr, src);
            ack->addPar("seq").setLongValue(ackSeq);
            send(ack, "pppOut");
        } else {
            EV_WARN << "Receiver unexpected kind=" << msg->getKind() << "\n";
        }
        delete msg;
    }

    virtual void finish() override {
        recordScalar("delivered", delivered);
    }
};
Define_Module(RdtReceiver);
