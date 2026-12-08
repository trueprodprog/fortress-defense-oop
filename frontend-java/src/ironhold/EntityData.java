package ironhold;

public class EntityData {
    public final String category; // FORTRESS, MINE, UNIT, PROJ
    public final int id;
    public final String team;     // DEFENDER, ENEMY, STRUCTURE, PROJ
    public final String type;
    public final double row;
    public final double col;
    public final int hp;
    public final int maxHp;
    public final int level;

    public EntityData(String category, int id, String team, String type,
                      double row, double col, int hp, int maxHp, int level) {
        this.category = category;
        this.id = id;
        this.team = team;
        this.type = type;
        this.row = row;
        this.col = col;
        this.hp = hp;
        this.maxHp = maxHp;
        this.level = level;
    }

    public int getSize() {
        if ("FORTRESS".equals(type)) return 5;
        if ("MINE".equals(type)) return 2;
        return 1;
    }
}