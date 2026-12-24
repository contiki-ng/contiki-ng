<?xml version="1.0" encoding="UTF-8"?>
<simconf version="2023090101">
  <simulation>
    <title>RPL lite: a root can start again after leaving</title>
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
      <source>[CONFIG_DIR]/code-rpl-root-restart/node.c</source>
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
 * Node 1 starts a DAG, leaves it through the routing API at 60 s, and calls
 * root_start() again at 120 s. The second root_start() should succeed and
 * node 2 should become reachable through the new DAG.
 *
 * When the root leaves, RPL lite removes the root's global address (it was
 * added as an autoconfigured address for the DAG prefix). root_start() only
 * adds that address the first time it is called, so the second call finds
 * no global address and fails.
 */
TIMEOUT(400000, log.testFailed());

var restartAt = -1;
var restartRet = -99;
var starts = 0;

while(true) {
  YIELD();

  if(id == 1) {
    var m = msg.match(/root_start returned (-?\d+)/);
    if(m) {
      starts++;
      log.log("root_start call " + starts + " returned " + m[1] + " at " + (time / 1000000) + " s\n");
      if(starts == 2) {
        restartAt = time;
        restartRet = parseInt(m[1]);
      }
    }
  }

  if(restartAt &gt;= 0 &amp;&amp; id == 2 &amp;&amp; msg.contains("Reachable 1")) {
    log.log("Node 2 reachable again " + ((time - restartAt) / 1000000) + " s after the restart\n");
    if(restartRet == 0) {
      log.testOK();
    }
  }

  if(restartAt &gt;= 0 &amp;&amp; time &gt; restartAt + 180000000) {
    log.log("Node 2 not reachable 180 s after the restart; root_start returned " + restartRet + "\n");
    log.testFailed();
  }
}</script>
      <active>true</active>
    </plugin_config>
  </plugin>
</simconf>
