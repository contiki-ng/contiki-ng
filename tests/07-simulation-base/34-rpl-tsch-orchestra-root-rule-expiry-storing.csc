<?xml version="1.0" encoding="UTF-8"?>
<simconf version="2023090101">
  <simulation>
    <title>RPL storing mode Orchestra root rule keeps the other root's link when a root expires</title>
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
      <description>RPL+TSCH+Orchestra node with the root rule</description>
      <source>[CONFIG_DIR]/code-orchestra-roots/node.c</source>
      <commands>$(MAKE) TARGET=cooja clean
$(MAKE) -j$(CPUS) node.cooja TARGET=cooja DEFINES=TEST_CONF_ROOT_A=1,TEST_CONF_ROOT_B=3,TEST_CONF_TX_NODE_ID=2,TEST_CONF_RX_NODE_ID=3,TEST_CONF_TX_START_SECONDS=7620,TEST_CONF_TX_INTERVAL_SECONDS=10,TEST_CONF_REQUIRED_RX_COUNT=20</commands>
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
          <pos x="50.000000" y="90.000000" />
        </interface_config>
        <interface_config>
          org.contikios.cooja.contikimote.interfaces.ContikiMoteID
          <id>2</id>
        </interface_config>
      </mote>
      <mote>
        <interface_config>
          org.contikios.cooja.interfaces.Position
          <pos x="300.000000" y="90.000000" />
        </interface_config>
        <interface_config>
          org.contikios.cooja.contikimote.interfaces.ContikiMoteID
          <id>3</id>
        </interface_config>
      </mote>
    </motetype>
  </simulation>
  <plugin>
    org.contikios.cooja.plugins.ScriptRunner
    <plugin_config>
      <script>/*
 * When one root expires, the root rule must keep its link to another root
 * that uses the same channel offset.
 *
 * Nodes 1 and 3 are both roots. All Tx links of the root rule share one
 * timeslot, and with the default 4-channel hopping sequence roots 1 and 3
 * get the same channel offset.
 *
 * Node 2 first hears only root 1. At 300 s root 1 moves out of range and
 * root 3 moves next to node 2, so node 2 joins root 3 and now knows both
 * roots. Root 1 is never heard again and expires about two hours later
 * (ROOT_ALIVE_TIME_SECONDS). Its removal used to remove the link to root 3
 * too, and the link was not added again, so frames to root 3 stayed queued.
 *
 * From 7620 s, after root 1 has expired, node 2 sends 20 packets to root 3,
 * one every 10 s. All must arrive.
 */
TIMEOUT(8400000, log.testFailed());

GENERATE_MSG(300000, "move-roots");

while(true) {
  YIELD();

  if(msg.equals("move-roots")) {
    log.log("Moving root 1 out of range and root 3 next to node 2\n");
    sim.getMoteWithID(1).getInterfaces().getPosition().setCoordinates(900, 900, 0);
    sim.getMoteWithID(3).getInterfaces().getPosition().setCoordinates(90, 90, 0);
  }

  if(id == 3 &amp;&amp; msg.contains("Received all test packets")) {
    log.log("Root 3 received all test packets from node 2\n");
    log.testOK();
  }
}</script>
      <active>true</active>
    </plugin_config>
    <bounds x="400" y="0" height="400" width="600" />
  </plugin>
</simconf>
