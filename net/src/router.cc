#include <omnetpp.h>
#include "helpers.h"
#include <map>
#include <sstream>
using namespace omnetpp;
using namespace std;

class Router : public cSimpleModule {
  private:
    map<long,int> rt; // dst -> gateIndex
    double lossProb = 0.0; // message drop probability (simulates UDP loss)
    cPar *rngp = nullptr;
  protected:
    void initialize() override {
        const char* s = par("routes").stringValue();
        stringstream ss(s ? s : "");
        string item;
        while (getline(ss, item, ',')) {
            if (item.empty()) continue;
            long d=-1; int g=-1;
            if (sscanf(item.c_str(), "%ld:%d", &d, &g) == 2) rt[d]=g;
        }
        lossProb = par("lossProb").doubleValue();
        rngp = &par("lossProb"); // just to have a param for RNG context
    }

    void maybeForward(cMessage *msg, int gateIndex) {
        if (uniform(0,1) < lossProb) {
            EV_WARN << "Router DROPPED message kind=" << msg->getKind()
                    << " to dst=" << DST(msg) << "\n";
            delete msg;
            return;
        }
        send(msg, "pppg$o", gateIndex);
    }

    void handleMessage(cMessage *msg) override {
        long dst = DST(msg);
        auto it = rt.find(dst);
        if (it != rt.end()) {
            int g = it->second;
            if (g >= 0 && g < gateSize("pppg")) { maybeForward(msg, g); return; }
        }
        // fallback: flood (skip incoming gate)
        int inIdx = msg->getArrivalGate()->getIndex();
        bool sent=false;
        for (int i=0; i<gateSize("pppg"); ++i) {
            if (i == inIdx) continue;
            maybeForward(msg->dup(), i);
            sent=true;
        }
        if (sent) delete msg; else delete msg;
    }
};
Define_Module(Router);
