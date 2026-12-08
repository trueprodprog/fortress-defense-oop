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

        // Top HUD (Row 1: Stats + Start Wave + Speed | Row 2: Event Feed)
        JPanel topPanel = new JPanel(new GridLayout(2, 1, 0, 4));
        topPanel.setBackground(new Color(28, 32, 38));
        topPanel.setBorder(BorderFactory.createEmptyBorder(6, 12, 6, 12));

        // Row 1: Stats
        statusLabel.setForeground(Color.WHITE);
        statusLabel.setFont(new Font("Monospaced", Font.BOLD, 14));
        topPanel.add(statusLabel);

        // Row 2: Start Wave + Speed on Left, Event Feed on Right
        JPanel topRow2 = new JPanel(new BorderLayout(12, 0));
        topRow2.setOpaque(false);

        JPanel actionControls = new JPanel(new FlowLayout(FlowLayout.LEFT, 5, 0));
        actionControls.setOpaque(false);

        JButton startWaveBtn = new JButton("Start Next Wave");
        startWaveBtn.setBackground(new Color(34, 139, 64));
        startWaveBtn.setForeground(Color.WHITE);
        startWaveBtn.setFont(new Font("SansSerif", Font.BOLD, 12));
        startWaveBtn.setOpaque(true);
        startWaveBtn.setBorderPainted(false);
        startWaveBtn.setFocusPainted(false);
        startWaveBtn.setMargin(new Insets(4, 12, 4, 12));
        startWaveBtn.addActionListener(e -> client.sendCommand("START_WAVE"));
        actionControls.add(startWaveBtn);

        JLabel speedLbl = new JLabel("Speed:");
        speedLbl.setForeground(Color.LIGHT_GRAY);
        speedLbl.setBorder(BorderFactory.createEmptyBorder(0, 8, 0, 2));
        actionControls.add(speedLbl);

        ButtonGroup speedGroup = new ButtonGroup();
        double[] speeds = {0.2, 1.0, 2.0, 5.0, 10.0};
        for (double s : speeds) {
            String label = (s == (int) s) ? ((int) s + "x") : (s + "x");
            JToggleButton speedBtn = new JToggleButton(label, s == 1.0);
            speedBtn.setMargin(new Insets(2, 6, 2, 6));
            speedBtn.addActionListener(e -> client.sendCommand("SPEED " + s));
            speedGroup.add(speedBtn);
            actionControls.add(speedBtn);
        }

        topRow2.add(actionControls, BorderLayout.WEST);

        eventLabel.setForeground(new Color(255, 215, 100));
        eventLabel.setFont(new Font("SansSerif", Font.PLAIN, 12));
        eventLabel.setHorizontalAlignment(SwingConstants.RIGHT);
        topRow2.add(eventLabel, BorderLayout.CENTER);

        topPanel.add(topRow2);

        // Center Grid
        GamePanel gamePanel = new GamePanel(config.getTileSize(), sharedState, this::handleGridClick);

        // Bottom Controls (Build, Upgrade, Repair, Quit)
        JPanel controls = new JPanel(new FlowLayout(FlowLayout.CENTER, 8, 8));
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