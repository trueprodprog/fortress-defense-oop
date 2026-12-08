package ironhold;

import javax.swing.*;
import java.awt.*;
import java.awt.event.MouseAdapter;
import java.awt.event.MouseEvent;
import java.util.function.BiConsumer;

public class GamePanel extends JPanel {
    public static final int ROWS = 30;
    public static final int COLS = 40;

    private final int tileSize;
    private final WorldState sharedState;
    private final BiConsumer<Integer, Integer> onTileClick;
    private int hoverRow = -1;
    private int hoverCol = -1;

    public GamePanel(int tileSize, WorldState sharedState, BiConsumer<Integer, Integer> onTileClick) {
        this.tileSize = tileSize;
        this.sharedState = sharedState;
        this.onTileClick = onTileClick;

        setPreferredSize(new Dimension(COLS * tileSize, ROWS * tileSize));
        setBackground(new Color(34, 49, 34));

        MouseAdapter mouseAdapter = new MouseAdapter() {
            @Override
            public void mouseMoved(MouseEvent e) {
                hoverCol = e.getX() / tileSize;
                hoverRow = e.getY() / tileSize;
                repaint();
            }

            @Override
            public void mousePressed(MouseEvent e) {
                int c = e.getX() / tileSize;
                int r = e.getY() / tileSize;
                if (r >= 0 && r < ROWS && c >= 0 && c < COLS) {
                    onTileClick.accept(r, c);
                }
            }
        };
        addMouseListener(mouseAdapter);
        addMouseMotionListener(mouseAdapter);
    }

    @Override
    protected void paintComponent(Graphics g) {
        super.paintComponent(g);
        Graphics2D g2 = (Graphics2D) g;
        g2.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);

        // 1. Spawn zone tint (cols 0..2)
        g2.setColor(new Color(85, 35, 35, 110));
        g2.fillRect(0, 0, 3 * tileSize, ROWS * tileSize);

        // 2. Grid lines
        g2.setColor(new Color(255, 255, 255, 25));
        for (int r = 0; r <= ROWS; r++) {
            g2.drawLine(0, r * tileSize, COLS * tileSize, r * tileSize);
        }
        for (int c = 0; c <= COLS; c++) {
            g2.drawLine(c * tileSize, 0, c * tileSize, ROWS * tileSize);
        }

        // 3. Hover highlight
        if (hoverRow >= 0 && hoverRow < ROWS && hoverCol >= 0 && hoverCol < COLS) {
            g2.setColor(new Color(255, 255, 255, 50));
            g2.fillRect(hoverCol * tileSize, hoverRow * tileSize, tileSize, tileSize);
        }

        // 4. Entities
        WorldState snap = sharedState.copy();
        for (EntityData e : snap.entities) {
            int px = (int) Math.round(e.col * tileSize);
            int py = (int) Math.round(e.row * tileSize);
            int sizePx = e.getSize() * tileSize;

            if ("PROJ".equals(e.category)) {
                g2.setColor("CANNONBALL".equals(e.type) ? Color.ORANGE : Color.YELLOW);
                int r = "CANNONBALL".equals(e.type) ? 8 : 5;
                g2.fillOval(px - r / 2, py - r / 2, r, r);
                continue;
            }

            g2.setColor(colorForEntity(e));
            if ("UNIT".equals(e.category)) {
                g2.fillOval(px + 2, py + 2, sizePx - 4, sizePx - 4);
            } else {
                g2.fillRoundRect(px + 1, py + 1, sizePx - 2, sizePx - 2, 6, 6);
            }

            // Label & level badge
            g2.setColor(Color.WHITE);
            g2.setFont(new Font("SansSerif", Font.BOLD, 10));
            String tag = shortLabel(e.type) + (e.level > 1 ? " L" + e.level : "");
            g2.drawString(tag, px + 3, py + sizePx - 4);

            // Health bar
            if (e.maxHp > 0 && e.hp < e.maxHp) {
                int barW = sizePx - 4;
                int filledW = (int) ((double) e.hp / e.maxHp * barW);
                g2.setColor(Color.DARK_GRAY);
                g2.fillRect(px + 2, py - 4, barW, 3);
                g2.setColor(Color.GREEN);
                g2.fillRect(px + 2, py - 4, Math.max(0, filledW), 3);
            }
        }
    }

    private Color colorForEntity(EntityData e) {
        switch (e.type) {
            case "FORTRESS":   return new Color(52, 110, 195);
            case "MINE":       return new Color(218, 165, 32);
            case "FOOTMAN":    return new Color(70, 175, 230);
            case "ARCHER":     return new Color(60, 200, 130);
            case "CANNON":     return new Color(155, 110, 220);
            case "GRUNT":      return new Color(210, 65, 65);
            case "WOLF_RIDER": return new Color(240, 125, 45);
            case "ORC_ARCHER": return new Color(185, 50, 115);
            default:           return Color.LIGHT_GRAY;
        }
    }

    private String shortLabel(String type) {
        switch (type) {
            case "FORTRESS":   return "FORT";
            case "MINE":       return "MINE";
            case "FOOTMAN":    return "FT";
            case "ARCHER":     return "AR";
            case "CANNON":     return "CN";
            case "GRUNT":      return "GR";
            case "WOLF_RIDER": return "WF";
            case "ORC_ARCHER": return "OA";
            default:           return type;
        }
    }
}