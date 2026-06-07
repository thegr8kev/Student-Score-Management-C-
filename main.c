#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STUDENTS 100
#define ID_LEN      9
#define NAME_LEN    50

typedef struct {
    char id[ID_LEN];
    char name[NAME_LEN];
    int  math;
    int  physics;
    int  c_lang;
    int  total;
    int  grade_rank;
    int  class_rank;
} Student;

/* ---------- 工具函数 ---------- */

/* 清除输入缓冲区 */
static void clear_input(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

/* qsort 比较函数：按总分降序 */
static int cmp_total(const void *a, const void *b) {
    return ((const Student *)b)->total - ((const Student *)a)->total;
}

/* qsort 比较函数：按数学降序 */
static int cmp_math(const void *a, const void *b) {
    return ((const Student *)b)->math - ((const Student *)a)->math;
}

/* qsort 比较函数：按物理降序 */
static int cmp_physics(const void *a, const void *b) {
    return ((const Student *)b)->physics - ((const Student *)a)->physics;
}

/* qsort 比较函数：按C语言降序 */
static int cmp_c_lang(const void *a, const void *b) {
    return ((const Student *)b)->c_lang - ((const Student *)a)->c_lang;
}

/* 验证学号：8位，前4位=2025，第5位=1/2/3，后3位为数字 */
static int valid_id(const char *id) {
    if (strlen(id) != 8)             return 0;
    if (strncmp(id, "2025", 4) != 0) return 0;
    if (id[4] < '1' || id[4] > '3')  return 0;
    for (int i = 5; i < 8; i++)
        if (id[i] < '0' || id[i] > '9') return 0;
    return 1;
}

/* ---------- 文件读写 ---------- */

/* 从 score.txt 加载数据，返回记录数，文件不存在或无效返回 0 */
static int load_students(Student students[]) {
    FILE *fp = fopen("score.txt", "r");
    if (!fp) {
        printf("无法打开 score.txt，请确认文件存在。\n");
        return 0;
    }

    int count = 0;
    char line[256];
    while (fgets(line, sizeof(line), fp) && count < MAX_STUDENTS) {
        Student s;
        char id[ID_LEN], name[NAME_LEN];
        int math, physics, c_lang;
        if (sscanf(line, "%8s %49s %d %d %d",
                   id, name, &math, &physics, &c_lang) != 5) {
            printf("警告：跳过格式错误的行: %s", line);
            continue;
        }
        if (!valid_id(id)) {
            printf("警告：学号 %s 格式不正确，跳过。\n", id);
            continue;
        }
        strcpy(s.id, id);
        strcpy(s.name, name);
        s.math    = math;
        s.physics = physics;
        s.c_lang  = c_lang;
        s.total      = 0;
        s.grade_rank = 0;
        s.class_rank = 0;
        students[count++] = s;
    }
    fclose(fp);

    if (count == MAX_STUDENTS) {
        printf("警告：已达到最大记录数 %d，多余数据将忽略。\n", MAX_STUDENTS);
    }
    if (count == 0)
        printf("score.txt 中没有有效数据。\n");
    else
        printf("成功加载 %d 条学生记录。\n", count);

    return count;
}

/* 将数据写入 score_rank.txt */
static void save_students(const Student students[], int count) {
    FILE *fp = fopen("score_rank.txt", "w");
    if (!fp) {
        printf("无法写入 score_rank.txt。\n");
        return;
    }
    fprintf(fp, "%-10s %-12s %-6s %-6s %-6s %-6s %-8s %-8s\n",
            "学号", "姓名", "数学", "物理", "C语言", "总分", "年级排名", "班级排名");
    fprintf(fp, "---------------------------------------------------------------\n");
    for (int i = 0; i < count; i++) {
        fprintf(fp, "%-10s %-12s %-6d %-6d %-6d %-6d %-8d %-8d\n",
                students[i].id, students[i].name,
                students[i].math, students[i].physics, students[i].c_lang,
                students[i].total, students[i].grade_rank, students[i].class_rank);
    }
    fclose(fp);
    printf("数据已保存到 score_rank.txt。\n");
}

/* ---------- 排名计算 ---------- */

/* 计算总分 -> 按总分降序排序 -> 分配年级排名和班级排名（同分同名次，跳跃排名） */
static void calculate_ranks(Student students[], int count) {
    for (int i = 0; i < count; i++)
        students[i].total = students[i].math + students[i].physics + students[i].c_lang;

    qsort(students, count, sizeof(Student), cmp_total);

    /* 年级排名 */
    for (int i = 0; i < count; i++) {
        if (i > 0 && students[i].total == students[i - 1].total)
            students[i].grade_rank = students[i - 1].grade_rank;
        else
            students[i].grade_rank = i + 1;
    }

    /* 班级排名：按班级分别计数 */
    int pos[4]   = {0};  /* 各班当前位置 */
    int prev[4]  = {0};  /* 各班上一人的总分 */
    int rank[4]  = {0};  /* 各班上一人的排名 */

    for (int i = 0; i < count; i++) {
        int c = students[i].id[4] - '0';
        pos[c]++;
        if (pos[c] == 1 || students[i].total != prev[c])
            students[i].class_rank = pos[c];
        else
            students[i].class_rank = rank[c];
        prev[c] = students[i].total;
        rank[c] = students[i].class_rank;
    }
}

/* ---------- 输出辅助 ---------- */

static void print_header(void) {
    printf("%-10s %-12s %-6s %-6s %-6s %-6s %-8s %-8s\n",
           "学号", "姓名", "数学", "物理", "C语言", "总分", "年级排名", "班级排名");
    printf("---------------------------------------------------------------\n");
}

static void print_student(const Student *s) {
    printf("%-10s %-12s %-6d %-6d %-6d %-6d %-8d %-8d\n",
           s->id, s->name, s->math, s->physics, s->c_lang,
           s->total, s->grade_rank, s->class_rank);
}

/* ---------- 菜单功能 ---------- */

/* 1. 年级成绩单 */
static void display_grade_report(Student students[], int count) {
    if (count <= 0) {
        printf("没有学生数据。\n");
        return;
    }
    calculate_ranks(students, count);

    print_header();
    double sum = 0.0;
    for (int i = 0; i < count; i++) {
        print_student(&students[i]);
        sum += students[i].total;
    }
    printf("\n年级平均总分: %.2f\n", sum / count);
}

/* 2. 查询班级成绩 */
static void query_class(const Student students[], int count) {
    if (count <= 0) {
        printf("没有学生数据。\n");
        return;
    }

    printf("请输入班级号 (1-3): ");
    int cls;
    if (scanf("%d", &cls) != 1 || cls < 1 || cls > 3) {
        printf("输入无效，请输入 1-3 之间的数字。\n");
        clear_input();
        return;
    }
    clear_input();

    Student matched[MAX_STUDENTS];
    int n = 0;
    for (int i = 0; i < count; i++)
        if (students[i].id[4] - '0' == cls)
            matched[n++] = students[i];

    if (n == 0) {
        printf("%d 班没有学生数据。\n", cls);
        return;
    }

    qsort(matched, n, sizeof(Student), cmp_total);

    print_header();
    double sum = 0.0;
    for (int i = 0; i < n; i++) {
        print_student(&matched[i]);
        sum += matched[i].total;
    }
    printf("\n%d 班平均总分: %.2f\n", cls, sum / n);
}

/* 3. 查询学生信息 */
static void query_student(const Student students[], int count) {
    if (count <= 0) {
        printf("没有学生数据。\n");
        return;
    }

    printf("请输入学生姓名: ");
    char name[NAME_LEN];
    scanf("%49s", name);
    clear_input();

    for (int i = 0; i < count; i++) {
        if (strcmp(students[i].name, name) == 0) {
            printf("姓名: %s\n",   students[i].name);
            printf("数学: %d\n",   students[i].math);
            printf("物理: %d\n",   students[i].physics);
            printf("C语言: %d\n",  students[i].c_lang);
            printf("总分: %d\n",   students[i].total);
            printf("年级排名: %d\n", students[i].grade_rank);
            printf("班级排名: %d\n", students[i].class_rank);
            return;
        }
    }
    printf("未找到姓名为 \"%s\" 的学生。\n", name);
}

/* 4. 按总分分数段查询 */
static void query_score_range(const Student students[], int count) {
    if (count <= 0) {
        printf("没有学生数据。\n");
        return;
    }

    printf("请输入分数段 (格式: 最低分-最高分，如 200-250): ");
    int low, high;
    if (scanf("%d-%d", &low, &high) != 2) {
        printf("输入格式错误，请使用 最低分-最高分 的格式。\n");
        clear_input();
        return;
    }
    clear_input();

    if (low > high) { int t = low; low = high; high = t; }

    Student matched[MAX_STUDENTS];
    int n = 0;
    for (int i = 0; i < count; i++)
        if (students[i].total >= low && students[i].total <= high)
            matched[n++] = students[i];

    if (n == 0) {
        printf("总分在 %d-%d 范围内没有学生。\n", low, high);
        return;
    }

    qsort(matched, n, sizeof(Student), cmp_total);

    print_header();
    for (int i = 0; i < n; i++)
        print_student(&matched[i]);
    printf("共 %d 名学生。\n", n);
}

/* 5. 按单科排序显示 */
static void display_by_subject(Student students[], int count) {
    if (count <= 0) {
        printf("没有学生数据。\n");
        return;
    }

    printf("请选择科目:\n");
    printf("  1. 数学\n");
    printf("  2. 物理\n");
    printf("  3. C语言\n");
    printf("请选择: ");

    int subj;
    if (scanf("%d", &subj) != 1 || subj < 1 || subj > 3) {
        printf("输入无效，请输入 1-3 之间的数字。\n");
        clear_input();
        return;
    }
    clear_input();

    /* 复制一份排序，不改变原始年级排名顺序 */
    Student sorted[MAX_STUDENTS];
    memcpy(sorted, students, count * sizeof(Student));

    const char *subj_name;
    double sum = 0.0;

    switch (subj) {
        case 1:
            qsort(sorted, count, sizeof(Student), cmp_math);
            subj_name = "数学";
            break;
        case 2:
            qsort(sorted, count, sizeof(Student), cmp_physics);
            subj_name = "物理";
            break;
        case 3:
            qsort(sorted, count, sizeof(Student), cmp_c_lang);
            subj_name = "C语言";
            break;
        default:
            return;
    }

    print_header();
    for (int i = 0; i < count; i++) {
        print_student(&sorted[i]);
        switch (subj) {
            case 1: sum += sorted[i].math;    break;
            case 2: sum += sorted[i].physics; break;
            case 3: sum += sorted[i].c_lang;  break;
        }
    }
    printf("\n%s 平均分: %.2f\n", subj_name, sum / count);
}

/* 6. 总分分数段统计 */
static void score_distribution(const Student students[], int count) {
    if (count <= 0) {
        printf("没有学生数据。\n");
        return;
    }

    /* 分段: <100, 100-149, 150-199, 200-249, 250-300 */
    typedef struct {
        int low, high;
        int cnt;
        const char *label;
    } Segment;

    Segment segs[] = {
        {   0,  99, 0, "  0 -  99" },
        { 100, 149, 0, "100 - 149" },
        { 150, 199, 0, "150 - 199" },
        { 200, 249, 0, "200 - 249" },
        { 250, 300, 0, "250 - 300" },
    };
    int n_segs = sizeof(segs) / sizeof(segs[0]);

    for (int i = 0; i < count; i++) {
        for (int j = 0; j < n_segs; j++) {
            if (students[i].total >= segs[j].low &&
                students[i].total <= segs[j].high) {
                segs[j].cnt++;
                break;
            }
        }
    }

    printf("\n========== 总分分数段统计 ==========\n");
    printf("%-14s %-8s %-s\n", "分数段", "人数", "比例");
    printf("------------------------------------\n");
    for (int i = 0; i < n_segs; i++) {
        double pct = (count > 0) ? (100.0 * segs[i].cnt / count) : 0.0;
        printf("%-14s %-8d %.1f%%\n", segs[i].label, segs[i].cnt, pct);
    }
    printf("------------------------------------\n");
    printf("总人数: %d\n", count);
}

/* ---------- 主循环 ---------- */

static void run(void) {
    Student students[MAX_STUDENTS];
    int count = load_students(students);
    if (count > 0) calculate_ranks(students, count);

    int choice;
    do {
        printf("\n========== 学生成绩管理系统 ==========\n");
        printf("1. 年级成绩单\n");
        printf("2. 查询班级成绩\n");
        printf("3. 查询学生信息\n");
        printf("4. 按总分分数段查询\n");
        printf("5. 按单科排序显示\n");
        printf("6. 总分分数段统计\n");
        printf("0. 退出程序\n");
        printf("======================================\n");
        printf("请选择: ");

        if (scanf("%d", &choice) != 1) {
            printf("输入无效，请输入数字。\n");
            clear_input();
            continue;
        }
        clear_input();

        switch (choice) {
            case 1: display_grade_report(students, count); break;
            case 2: query_class(students, count);          break;
            case 3: query_student(students, count);        break;
            case 4: query_score_range(students, count);    break;
            case 5: display_by_subject(students, count);   break;
            case 6: score_distribution(students, count);   break;
            case 0:
                if (count > 0) save_students(students, count);
                printf("感谢使用，再见！\n");
                break;
            default:
                printf("无效选项，请重新选择。\n");
        }
    } while (choice != 0);
}

/* ---------- 入口 ---------- */

int main(void) {
    run();
    return 0;
}
