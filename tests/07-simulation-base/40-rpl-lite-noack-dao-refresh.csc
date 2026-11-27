<?xml version="1.0" encoding="UTF-8"?>
<simconf version="2023090101">
  <simulation>
    <title>RPL lite: no DIO timer reset on DAO refresh without DAO-ACK</title>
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
      <source>[CONFIG_DIR]/code-rpl-noack-trickle/node.c</source>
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
 * Root 1 and one child, node 2, with DAO-ACK off. Node 2 refreshes its DAO
 * about every 13-14 minutes. It should reset its DIO timer once, when it
 * first becomes reachable, and not again on each refresh. A reset sends the
 * timer back to Imin, so the node sends a new burst of DIOs every time.
 *
 * The test runs for 80 minutes and counts node 2's "Reachable" resets, DAOs
 * and DIOs.
 */
TIMEOUT(4900000, log.testFailed());

var resets = 0;
var daos = 0;
var dios = 0;
var diosLate = 0;

while(true) {
  YIELD();

  if(id == 2) {
    if(msg.contains("reset DIO timer (Reachable)")) {
      resets++;
      log.log("Node 2 reset its DIO timer (Reachable) at " + (time / 1000000) + " s, reset " + resets + "\n");
    }
    if(msg.contains("sending a DAO")) {
      daos++;
      log.log("Node 2 sent DAO " + daos + " at " + (time / 1000000) + " s\n");
    }
    if(msg.contains("sending a multicast-DIO")) {
      dios++;
      if(time &gt;= 1200000000) {
        diosLate++;
      }
    }
  }

  if(time &gt;= 4800000000) {
    log.log("Node 2: " + daos + " DAOs, " + resets + " Reachable resets, " + dios + " DIOs (" + diosLate + " after 20 min)\n");
    if(daos &gt;= 4 &amp;&amp; resets == 1) {
      log.testOK();
    } else {
      log.testFailed();
    }
  }
}</script>
      <active>true</active>
    </plugin_config>
  </plugin>
</simconf>
