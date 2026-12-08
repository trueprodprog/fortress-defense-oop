package ironhold;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.PrintWriter;
import java.net.Socket;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

public class SocketClient {
    private final String host;
    private final int port;
    private final WorldState sharedState;
    private Socket socket;
    private PrintWriter out;
    private volatile boolean running = false;

    public SocketClient(String host, int port, WorldState sharedState) {
        this.host = host;
        this.port = port;
        this.sharedState = sharedState;
    }

    public void connect() throws IOException {
        socket = new Socket(host, port);
        out = new PrintWriter(socket.getOutputStream(), true);
        running = true;

        Thread readerThread = new Thread(this::readLoop, "TcpReaderThread");
        readerThread.setDaemon(true);
        readerThread.start();
    }

    public synchronized void sendCommand(String cmd) {
        if (out != null && running) {
            out.println(cmd);
        }
    }

    public void close() {
        sendCommand("QUIT");
        running = false;
        try {
            if (socket != null && !socket.isClosed()) {
                socket.close();
            }
        } catch (IOException ignored) {}
    }

    private void readLoop() {
        try (BufferedReader in = new BufferedReader(new InputStreamReader(socket.getInputStream()))) {
            List<EntityData> frameEntities = new ArrayList<>();
            String line;

            while (running && (line = in.readLine()) != null) {
                if (line.equals("END_TICK")) {
                    synchronized (sharedState) {
                        sharedState.entities = new ArrayList<>(frameEntities);
                    }
                    frameEntities.clear();
                } else if (line.startsWith("META|")) {
                    Map<String, String> kv = parseFields(line, 1);
                    synchronized (sharedState) {
                        sharedState.wave = Integer.parseInt(kv.getOrDefault("wave", "0"));
                        sharedState.maxWaves = Integer.parseInt(kv.getOrDefault("maxWaves", "20"));
                        sharedState.gold = Integer.parseInt(kv.getOrDefault("gold", "0"));
                        sharedState.fortressHp = Integer.parseInt(kv.getOrDefault("fortressHp", "500"));
                        sharedState.fortressMaxHp = Integer.parseInt(kv.getOrDefault("fortressMaxHp", "500"));
                        sharedState.fortressLvl = Integer.parseInt(kv.getOrDefault("fortressLvl", "1"));
                        sharedState.status = kv.getOrDefault("status", "WAITING");
                    }
                } else if (line.startsWith("EVENT|MSG:")) {
                    String msg = line.substring("EVENT|MSG:".length());
                    synchronized (sharedState) {
                        sharedState.lastEvent = msg;
                    }
                } else if (line.startsWith("FORTRESS|") || line.startsWith("MINE|")) {
                    String category = line.startsWith("FORTRESS|") ? "FORTRESS" : "MINE";
                    Map<String, String> kv = parseFields(line, 1);
                    frameEntities.add(new EntityData(
                            category,
                            Integer.parseInt(kv.getOrDefault("id", "0")),
                            "STRUCTURE",
                            category,
                            Double.parseDouble(kv.getOrDefault("row", "0")),
                            Double.parseDouble(kv.getOrDefault("col", "0")),
                            Integer.parseInt(kv.getOrDefault("hp", "100")),
                            Integer.parseInt(kv.getOrDefault("maxHp", "100")),
                            Integer.parseInt(kv.getOrDefault("lvl", "1"))
                    ));
                } else if (line.startsWith("UNIT|")) {
                    Map<String, String> kv = parseFields(line, 1);
                    frameEntities.add(new EntityData(
                            "UNIT",
                            Integer.parseInt(kv.getOrDefault("id", "0")),
                            kv.getOrDefault("team", "DEFENDER"),
                            kv.getOrDefault("type", "FOOTMAN"),
                            Double.parseDouble(kv.getOrDefault("row", "0")),
                            Double.parseDouble(kv.getOrDefault("col", "0")),
                            Integer.parseInt(kv.getOrDefault("hp", "50")),
                            Integer.parseInt(kv.getOrDefault("maxHp", "50")),
                            Integer.parseInt(kv.getOrDefault("lvl", "1"))
                    ));
                } else if (line.startsWith("PROJ|")) {
                    Map<String, String> kv = parseFields(line, 1);
                    frameEntities.add(new EntityData(
                            "PROJ",
                            0,
                            "PROJ",
                            kv.getOrDefault("type", "ARROW"),
                            Double.parseDouble(kv.getOrDefault("row", "0")),
                            Double.parseDouble(kv.getOrDefault("col", "0")),
                            1, 1, 1
                    ));
                }
            }
        } catch (IOException e) {
            synchronized (sharedState) {
                sharedState.status = "DISCONNECTED";
                sharedState.lastEvent = "Disconnected from server.";
            }
        }
    }

    private Map<String, String> parseFields(String line, int startIdx) {
        Map<String, String> map = new HashMap<>();
        String[] parts = line.split("\\|");
        for (int i = startIdx; i < parts.length; i++) {
            int colon = parts[i].indexOf(':');
            if (colon > 0) {
                map.put(parts[i].substring(0, colon), parts[i].substring(colon + 1));
            }
        }
        return map;
    }
}