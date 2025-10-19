package rdtproj;

simple RdtSender {
    parameters:
        int address;
        int peerAddr;
        int numPackets = default(10);
        int payloadBytes = default(1000);
        double timeout @unit(s) = default(1s);
    gates:
        output pppOut;
        input  pppIn;
}

simple RdtReceiver {
    parameters:
        int address;
    gates:
        output pppOut;
        input  pppIn;
}

simple Router {
    parameters:
        string routes = default("");   // "1:0,2:1" etc
        double lossProb = default(0);  // 0..1 drop probability
    gates:
        inout pppg[2];                 // bidirectional gates
}

network SimpleNet {
    submodules:
        s: RdtSender {
            parameters:
                address = 1;
                peerAddr = 2;
                numPackets = 8;
                payloadBytes = 800;
                timeout = 1s;
        }
        r: RdtReceiver {
            parameters:
                address = 2;
        }
        rt: Router {
            parameters:
                routes = "1:0,2:1";
                lossProb = 0.1;
        }

    connections allowunconnected:
        s.pppOut --> rt.pppg$i[0];
        rt.pppg$o[0] --> s.pppIn;

        r.pppOut --> rt.pppg$i[1];
        rt.pppg$o[1] --> r.pppIn;
}
