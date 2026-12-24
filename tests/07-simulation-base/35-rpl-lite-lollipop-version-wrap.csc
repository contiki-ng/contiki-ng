<?xml version="1.0" encoding="UTF-8"?>
<simconf version="2023090101">
  <simulation>
    <title>RPL lite: nodes follow a restarted root after the DAG version has wrapped</title>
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
      <source>[CONFIG_DIR]/code-rpl-lollipop/node.c</source>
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
 * The root's DAG version moves step by step into the circular region (4),
 * then the root restarts at version 240. By RFC 6550, Section 7.2, 240 is
 * the greater version (256 + 4 - 240 &gt; 16), so nodes 2 and 3 must move to
 * the root's version.
 *
 * rpl_lollipop_greater_than(4, 240) is also true, so the nodes ignore the
 * root's new DIOs as old.
 */
TIMEOUT(1200000, log.testFailed());

var restarted = false;
var version = {};

while(true) {
  YIELD();

  if(id == 1 &amp;&amp; msg.contains("Restarting root")) {
    log.log("Root restarted at " + time + ". Versions before: node 2 " + version[2] + ", node 3 " + version[3] + "\n");
    if(version[2] != 4 || version[3] != 4) {
      log.log("Nodes did not reach version 4 before the restart\n");
      log.testFailed();
    }
    restarted = true;
    delete version[1];
  }

  var m = msg.match(/Status: joined (\d+) version (\d+)/);
  if(m) {
    version[id] = parseInt(m[2]);
    if(time % 60000000 &lt; 10000000) {
      log.log("Node " + id + " at " + time + ": " + msg + "\n");
    }
    if(restarted &amp;&amp; version[1] != undefined
       &amp;&amp; version[1] == version[2] &amp;&amp; version[1] == version[3]) {
      log.log("All nodes are on the root's version " + version[1] + " at " + time + "\n");
      log.testOK();
    }
  }
}</script>
      <active>true</active>
    </plugin_config>
  </plugin>
</simconf>
