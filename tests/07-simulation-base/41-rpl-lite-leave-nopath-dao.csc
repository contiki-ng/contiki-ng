<?xml version="1.0" encoding="UTF-8"?>
<simconf version="2023090101">
  <simulation>
    <title>RPL lite: a node that leaves sends a no-path DAO</title>
    <randomseed>123456</randomseed>
    <motedelay_us>1000000</motedelay_us>
    <radiomedium>
      org.contikios.cooja.radiomediums.UDGM
      <transmitting_range>50.0</transmitting_range>
      <interference_range>100.0</interference_range>
      <success_ratio_tx>1.0</success_ratio_tx>
      <success_ratio_rx>1.0</success_ratio_rx>
    </radiomedium>
    <events>
      <logoutput>40000</logoutput>
    </events>
    <motetype>
      org.contikios.cooja.contikimote.ContikiMoteType
      <description>RPL lite node</description>
      <source>[CONFIG_DIR]/code-rpl-leave-dao/node.c</source>
      <commands>$(MAKE) TARGET=cooja clean
$(MAKE) -j$(CPUS) node.cooja TARGET=cooja</commands>
      <moteinterface>org.contikios.cooja.interfaces.Position</moteinterface>
      <moteinterface>org.contikios.cooja.interfaces.Battery</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiVib</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiMoteID</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiRS232</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiBeeper</moteinterface>
      <moteinterface>org.contikios.cooja.interfaces.IPAddress</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiRadio</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiButton</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiPIR</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiClock</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiLED</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiCFS</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiEEPROM</moteinterface>
      <moteinterface>org.contikios.cooja.interfaces.Mote2MoteRelations</moteinterface>
      <moteinterface>org.contikios.cooja.interfaces.MoteAttributes</moteinterface>
      <mote>
        <interface_config>
          org.contikios.cooja.interfaces.Position
          <pos x="50.000000" y="50.000000" />
        </interface_config>
        <interface_config>
          org.contikios.cooja.contikimote.interfaces.ContikiMoteID
          <id>1</id>
        </interface_config>
      </mote>
      <mote>
        <interface_config>
          org.contikios.cooja.interfaces.Position
          <pos x="80.000000" y="50.000000" />
        </interface_config>
        <interface_config>
          org.contikios.cooja.contikimote.interfaces.ContikiMoteID
          <id>2</id>
        </interface_config>
      </mote>
    </motetype>
  </simulation>
  <plugin>
    org.contikios.cooja.plugins.ScriptRunner
    <plugin_config>
      <script>/*
 * Root 1 and one child, node 2. Node 2 calls leave_network() at 120 s.
 * RPL lite says it issues a no-path DAO when it leaves, so the root should
 * expire its route to node 2 (UIP_SR_REMOVAL_DELAY, 60 s, plus up to 60 s
 * for the periodic check). Node 2 stays out for 5 minutes, so it does not
 * send a new DAO in this time.
 *
 * Without the no-path DAO, the root keeps the route until the DAO lifetime
 * runs out (30 minutes by default).
 */
TIMEOUT(600000, log.testFailed());

var leftAt = -1;
var reachable = -1;
var nopath = false;
var routes = -1;

while(true) {
  YIELD();

  if(id == 2) {
    var m = msg.match(/Leaving, reachable (\d+)/);
    if(m) {
      leftAt = time;
      reachable = parseInt(m[1]);
      log.log("Node 2 left at " + (time / 1000000) + " s, reachable before: " + reachable + "\n");
    }
  }

  if(id == 1) {
    if(msg.contains("received a No-path DAO")) {
      nopath = true;
      log.log("Root got a no-path DAO at " + (time / 1000000) + " s\n");
    }
    var r = msg.match(/Routes: (\d+)/);
    if(r &amp;&amp; parseInt(r[1]) != routes) {
      routes = parseInt(r[1]);
      log.log("Root has " + routes + " nodes in its routing table at " + (time / 1000000) + " s\n");
    }
  }

  if(leftAt &gt;= 0 &amp;&amp; reachable == 1 &amp;&amp; routes == 1) {
    log.log("Root dropped node 2 " + ((time - leftAt) / 1000000) + " s after it left\n");
    log.testOK();
  }

  if(leftAt &gt;= 0 &amp;&amp; time &gt; leftAt + 150000000) {
    log.log("Root still has " + routes + " nodes 150 s after node 2 left. No-path DAO seen: " + nopath + "\n");
    log.testFailed();
  }
}</script>
      <active>true</active>
    </plugin_config>
  </plugin>
</simconf>
