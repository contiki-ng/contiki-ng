<?xml version="1.0" encoding="UTF-8"?>
<simconf version="2023090101">
  <simulation>
    <title>RPL lite: a node that loses all parents poisons its sub-DODAG</title>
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
      <source>[CONFIG_DIR]/code-rpl-poison/node.c</source>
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
      <mote>
        <interface_config>
          org.contikios.cooja.interfaces.Position
          <pos x="110.000000" y="50.000000" />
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
 * A chain: root 1, node 2, node 3. At 300 s the root moves out of range.
 * Node 2 then has no parent. It must poison its sub-DODAG by sending a DIO
 * with infinite rank (65535) soon after, so that node 3 stops using it.
 *
 * In RPL lite, the "no parent" path sets the state to DAG_INITIALIZED and
 * then resets the DIO timer. The reset and the timer only act when the node
 * is ready to advertise (DAG_REACHABLE), so no DIO is sent.
 */
TIMEOUT(1500000, log.testFailed());

var moved = false;
var noParentAt = -1;
var parent3 = -1;

while(true) {
  YIELD();

  if(!moved &amp;&amp; time &gt;= 300000000) {
    sim.getMoteWithID(1).getInterfaces().getPosition().setCoordinates(1000, 1000, 0);
    log.log("Moved the root out of range at " + time + "\n");
    moved = true;
  }

  if(id == 3) {
    var m = msg.match(/Status: state \d+ rank \d+ parent (\d+)/);
    if(m &amp;&amp; parseInt(m[1]) != parent3) {
      parent3 = parseInt(m[1]);
      log.log("Node 3 parent is now " + parent3 + " at " + time + "\n");
    }
  }

  if(moved &amp;&amp; id == 2 &amp;&amp; noParentAt &lt; 0 &amp;&amp; msg.contains("no parent, scheduling periodic DIS")) {
    noParentAt = time;
    log.log("Node 2 has no parent at " + time + "\n");
  }

  if(noParentAt &gt;= 0 &amp;&amp; id == 2 &amp;&amp; msg.contains("sending a multicast-DIO with rank 65535")) {
    log.log("Node 2 poisoned its sub-DODAG " + (time - noParentAt) / 1000 + " ms after losing its parent\n");
    log.testOK();
  }

  if(noParentAt &gt;= 0 &amp;&amp; time &gt; noParentAt + 120000000) {
    log.log("Node 2 sent no poison DIO within 120 s. Node 3 parent: " + parent3 + "\n");
    log.testFailed();
  }
}</script>
      <active>true</active>
    </plugin_config>
  </plugin>
</simconf>
