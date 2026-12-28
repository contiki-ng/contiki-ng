<?xml version="1.0" encoding="UTF-8"?>
<simconf version="2023090101">
  <simulation>
    <title>RPL non-storing mode Orchestra TSCH unicast to former time source</title>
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
      <description>RPL+TSCH+Orchestra node</description>
      <source>[CONFIG_DIR]/code-orchestra-txrx/node.c</source>
      <commands>$(MAKE) TARGET=cooja clean
$(MAKE) -j$(CPUS) node.cooja TARGET=cooja DEFINES=TEST_CONF_TX_NODE_ID=3,TEST_CONF_RX_NODE_ID=2,TEST_CONF_USE_LINKLOCAL=1,TEST_CONF_USE_OF0=1,TEST_CONF_TX_START_SECONDS=600,TEST_CONF_TX_INTERVAL_SECONDS=10,TEST_CONF_REQUIRED_RX_COUNT=10</commands>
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
          <pos x="0.000000" y="0.000000" />
        </interface_config>
        <interface_config>
          org.contikios.cooja.contikimote.interfaces.ContikiMoteID
          <id>1</id>
        </interface_config>
      </mote>
      <mote>
        <interface_config>
          org.contikios.cooja.interfaces.Position
          <pos x="40.000000" y="0.000000" />
        </interface_config>
        <interface_config>
          org.contikios.cooja.contikimote.interfaces.ContikiMoteID
          <id>2</id>
        </interface_config>
      </mote>
      <mote>
        <interface_config>
          org.contikios.cooja.interfaces.Position
          <pos x="80.000000" y="0.000000" />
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
 * Simulation of a unicast transmission to a former TSCH time source with
 * the unicast_per_neighbor_rpl_ns rule (RPL non-storing mode).
 *
 * Node 3 starts in range of node 2 only. It joins TSCH with node 2 as its
 * time source and takes node 2 as its RPL parent. 30 s later node 3 is moved
 * to a position where it hears both the root and node 2. RPL switches node 3's
 * parent to the root, and the TSCH time source follows.
 *
 * Node 2 is still a neighbour of node 3 after the switch. Node 3 then sends
 * application packets to node 2's link-local address. The same situation
 * arises in normal RPL operation when node 3 sends a unicast DIO probe to
 * node 2.
 *
 * Before the fix, the rule's new_time_source() removed the Tx link at node 2's
 * timeslot, although node 2 was still a neighbour, while select_packet() kept
 * assigning frames to node 2 to that timeslot. With the TSCH link selector the
 * frames were never sent and filled the queue. Correct behaviour is to keep a
 * Tx link to node 2, or to use the common slotframe.
 */
TIMEOUT(900000);

timeout_function = function() {
  log.log("Node 3 sent " + sent + " test packets, node 2 received " + received + "\n");
};

var requested = false;
var moved = false;
var switched = false;
var sent = 0;
var received = 0;

while(true) {
  YIELD();

  if(id == 3 &amp;&amp; !moved &amp;&amp; !requested &amp;&amp; msg.contains("update time source:")
     &amp;&amp; msg.endsWith("-&gt; 0002.0002.0002.0002")) {
    log.log("Node 3 has node 2 as its time source\n");
    requested = true;
    GENERATE_MSG(30000, "move-node-3");
  }

  if(msg.equals("move-node-3") &amp;&amp; !moved) {
    log.log("Moving node 3 into range of the root\n");
    sim.getMoteWithID(3).getInterfaces().getPosition().setCoordinates(30, 30, 0);
    moved = true;
  }

  if(id == 3 &amp;&amp; moved &amp;&amp; msg.contains("update time source: 0002.0002.0002.0002 -&gt; 0001.0001.0001.0001")) {
    log.log("Node 3 switched its time source from node 2 to the root\n");
    switched = true;
  }

  if(id == 3 &amp;&amp; msg.contains("Sending test packet")) {
    sent++;
  }

  if(id == 2 &amp;&amp; msg.contains("Received test packet")) {
    received++;
  }

  if(id == 3 &amp;&amp; msg.contains("Sending test packet") &amp;&amp; !switched) {
    log.log("Node 3 did not switch its time source before sending; test setup did not work\n");
    log.testFailed();
  }

  if(msg.contains("! add packet failed") || msg.contains("! can't send packet")) {
    log.log("TSCH queue error on node " + id + ": " + msg + "\n");
  }

  if(id == 2 &amp;&amp; msg.contains("Received all test packets")) {
    log.log("Node 2 received all test packets from node 3\n");
    log.testOK();
  }
}</script>
      <active>true</active>
    </plugin_config>
    <bounds x="400" y="0" height="400" width="600" />
  </plugin>
</simconf>
