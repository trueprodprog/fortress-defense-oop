package ironhold;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

public class WorldState {
    public int wave = 0;
    public int maxWaves = 20;
    public int gold = 250;
    public int fortressHp = 500;
    public int fortressMaxHp = 500;
    public int fortressLvl = 1;
    public String status = "DISCONNECTED";
    public String lastEvent = "Connecting to C++ backend...";
    public List<EntityData> entities = Collections.emptyList();

    public synchronized WorldState copy() {
        WorldState s = new WorldState();
        s.wave = this.wave;
        s.maxWaves = this.maxWaves;
        s.gold = this.gold;
        s.fortressHp = this.fortressHp;
        s.fortressMaxHp = this.fortressMaxHp;
        s.fortressLvl = this.fortressLvl;
        s.status = this.status;
        s.lastEvent = this.lastEvent;
        s.entities = new ArrayList<>(this.entities);
        return s;
    }
}