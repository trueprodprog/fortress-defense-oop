package ironhold;

import javax.swing.*;
import java.awt.*;
import java.awt.event.WindowAdapter;
import java.awt.event.WindowEvent;

public class MainFrame extends JFrame {
    private final WorldState sharedState;
    private final SocketClient client;
    private final JLabel statusLabel = new JLabel();
    private final JLabel eventLabel = new JLabel();
    private String selectedAction = "BUILD FOOTMAN";

    public MainFrame(ConfigManager config, WorldState sharedState, SocketClient client) {
        super("Ironhold Siege — " + config.getPlayerName());
        this.sharedState = sharedState;
        this.client = client;

        setDefaultCloseOperation(JFrame.DO_NOTHING_ON_CLOSE);
        addWindowListener(new WindowAdapter() {
            @Override
            public void windowClosing(WindowEvent e) {
                client.close();
                dispose();
                System.exit(0);
            }
        });

        // Top HUD
        JPanel topPanel = new JPanel(new BorderLayout());
        topPanel.setBackground(new Color(28, 32, 38));
        topPanel.setBorder(BorderFactory.createEmptyBorder(8, 12, 8, 12));

        statusLabel.setForeground(Color.WHITE);
        statusLabel.setFont(new Font("Monospaced", Font.BOLD, 14));
        eventLabel.setForeground(new Color(255, 215, 100));
        eventLabel.setFont(new Font("SansSerif", Font.PLAIN, 13));

        topPanel.add(statusLabel, BorderLayout.WEST);
        topPanel.add(eventLabel, BorderLayout.EAST);

        // Center Grid
        GamePanel gamePanel = new GamePanel(config.getTileSize(), sharedState, this::handleGridClick);

        // Bottom Controls
        JPanel controls = new JPanel(new FlowLayout(FlowLayout.LEFT, 8, 8));
        controls.setBackground(new Color(38, 43, 50));

        ButtonGroup modeGroup = new ButtonGroup();
        addToolToggle(controls, modeGroup, "Footman (40g)", "BUILD FOOTMAN", true);
        addToolToggle(controls, modeGroup, "Archer (70g)", "BUILD ARCHER", false);
        addToolToggle(controls, modeGroup, "Cannon (150g)", "BUILD CANNON", false);
        addToolToggle(controls, modeGroup, "Gold Mine (100g)", "BUILD MINE", false);
        addToolToggle(controls, modeGroup, "Upgrade Tile", "UPGRADE", false);

        JButton repairBtn = new JButton("Repair Fortress (80g)");
        repairBtn.addActionListener(e -> client.sendCommand("REPAIR_FORTRESS"));
        controls.add(repairBtn);

        JButton startWaveBtn = new JButton("Start Next Wave");
        startWaveBtn.setBackground(new Color(46, 145, 75));
        startWaveBtn.setForeground(Color.WHITE);
        startWaveBtn.setOpaque(true);
        startWaveBtn.addActionListener(e -> client.sendCommand("START_WAVE"));
        controls.add(startWaveBtn);

        JButton quitBtn = new JButton("Quit");
        quitBtn.addActionListener(e -> {
            client.close();
            dispose();
            System.exit(0);
        });
        controls.add(quitBtn);

        setLayout(new BorderLayout());
        add(topPanel, BorderLayout.NORTH);
        add(gamePanel, BorderLayout.CENTER);
        add(controls, BorderLayout.SOUTH);

        pack();
        setResizable(false);
        setLocationRelativeTo(null);

        // 20 FPS Swing UI refresh timer
        new Timer(50, e -> {
            WorldState snap = sharedState.copy();
            statusLabel.setText(String.format(
                    "Wave: %d/%d | Gold: %dg | Fortress: %d/%d (Lvl %d) | [%s]",
                    snap.wave, snap.maxWaves, snap.gold,
                    snap.fortressHp, snap.fortressMaxHp, snap.fortressLvl, snap.status
            ));
            eventLabel.setText(snap.lastEvent);
            gamePanel.repaint();
        }).start();
    }

    private void addToolToggle(JPanel panel, ButtonGroup group, String label, String commandPrefix, boolean selected) {
        JToggleButton btn = new JToggleButton(label, selected);
        btn.addActionListener(e -> selectedAction = commandPrefix);
        group.add(btn);
        panel.add(btn);
    }

    private void handleGridClick(int row, int col) {
        if ("UPGRADE".equals(selectedAction)) {
            client.sendCommand("UPGRADE " + row + " " + col);
        } else {
            client.sendCommand(selectedAction + " " + row + " " + col);
        }
    }
}