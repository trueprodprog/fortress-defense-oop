package ironhold;

import javax.swing.*;

public class Main {
    public static void main(String[] args) {
        ConfigManager config = new ConfigManager("config/settings.cfg");
        WorldState sharedState = new WorldState();
        SocketClient client = new SocketClient(config.getHost(), config.getPort(), sharedState);

        try {
            client.connect();
        } catch (Exception e) {
            JOptionPane.showMessageDialog(
                    null,
                    "Could not connect to C++ backend at " + config.getHost() + ":" + config.getPort()
                            + "\nStart ironhold_server first, then relaunch.",
                    "Connection Error",
                    JOptionPane.ERROR_MESSAGE
            );
            System.exit(1);
        }

        SwingUtilities.invokeLater(() -> {
            MainFrame frame = new MainFrame(config, sharedState, client);
            frame.setVisible(true);
        });
    }
}