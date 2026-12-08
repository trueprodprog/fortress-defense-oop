package ironhold;

import java.io.FileInputStream;
import java.io.IOException;
import java.util.Properties;

public class ConfigManager {
    private String host = "127.0.0.1";
    private int port = 5050;
    private String playerName = "Commander";
    private int tileSize = 24;

    public ConfigManager(String path) {
        Properties props = new Properties();
        try (FileInputStream fis = new FileInputStream(path)) {
            props.load(fis);
            host = props.getProperty("host", host).trim();
            port = Integer.parseInt(props.getProperty("port", String.valueOf(port)).trim());
            playerName = props.getProperty("playerName", playerName).trim();
            tileSize = Integer.parseInt(props.getProperty("tileSize", String.valueOf(tileSize)).trim());
        } catch (IOException | NumberFormatException e) {
            System.out.println("[ConfigManager] Using default settings (" + e.getMessage() + ")");
        }
    }

    public String getHost() { return host; }
    public int getPort() { return port; }
    public String getPlayerName() { return playerName; }
    public int getTileSize() { return tileSize; }
}