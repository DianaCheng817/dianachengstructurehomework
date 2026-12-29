#include "intel.h"
#include "../test.h"

static int reports_are(const IntelNode *r, const int ids[], int n) {
    for (int i = 0; i < n; ++i) {
        if (!r || r->id != ids[i]) return 0;
        r = r->next;
    }
    return r == NULL;
}

static int test_intel(void) {
    HashTable t;
    init_table(&t);
    puts("\n  1/7 逐字节计算桶号，注意中文的无符号字节");
    EXPECT(hash("A") == 2 && hash("A1") == 6);
    EXPECT(hash("神农鼎") == 4 && hash("船舶") == 4);
    EXPECT(hash("宇文太师") == 5 && hash("运鼎路线") == 0);
    EXPECT(hash("皇帝") == 3 && hash("太监") == 1 && hash("玉儿") == 6);

    puts("  2/7 空表未命中，首次插入要保留关键词的副本");
    EXPECT(search(&t,"神农鼎") == NULL);
    char key[KEY_CAP] = "神农鼎";
    EXPECT(insert(&t,key,9) == 1);
    strcpy(key,"船舶");
    Keyword *ding = t.buckets[4];
    EXPECT(ding && !strcmp(ding->key,"神农鼎") && !ding->next);
    EXPECT(ding->reports && search(&t,"神农鼎") == ding->reports);
    EXPECT(reports_are(ding->reports,(int[]){9},1));

    puts("  3/7 关键词冲突时头插，能查到桶尾，桶内查无此词返回 NULL");
    EXPECT(insert(&t,key,9) == 1);
    Keyword *boat = t.buckets[4];
    EXPECT(boat && !strcmp(boat->key,"船舶") && boat->next == ding && !ding->next);
    EXPECT(boat->reports && boat->reports != ding->reports);
    EXPECT(search(&t,"船舶") == boat->reports && search(&t,"神农鼎") == ding->reports);
    EXPECT(search(&t,"斥候") == NULL);

    puts("  4/7 同一词的编号按收到顺序尾插，不能排序或覆盖旧编号");
    EXPECT(insert(&t,"神农鼎",2) == 1 && insert(&t,"神农鼎",5) == 1);
    EXPECT(reports_are(search(&t,"神农鼎"),(int[]){9,2,5},3));
    EXPECT(reports_are(search(&t,"船舶"),(int[]){9},1));

    puts("  5/7 头、中、尾重复都跳过，同一编号仍可关联别的词");
    const IntelNode *head = ding->reports;
    EXPECT(insert(&t,"神农鼎",9) == 0 && insert(&t,"神农鼎",2) == 0);
    EXPECT(insert(&t,"神农鼎",5) == 0 && insert(&t,"船舶",2) == 1);
    EXPECT(t.buckets[4] == boat && boat->next == ding && ding->reports == head);
    EXPECT(reports_are(search(&t,"神农鼎"),(int[]){9,2,5},3));
    EXPECT(reports_are(search(&t,"船舶"),(int[]){9,2},2));

    puts("  6/7 多个桶和长冲突链互不干扰");
    for (int i = 0; i < 64; ++i) {
        snprintf(key,sizeof key,"记录-%d",i);
        EXPECT(hash(key) < TABLE_SIZE);
        EXPECT(insert(&t,key,i+1) == 1);
    }
    for (int i = 63; i >= 0; --i) {
        snprintf(key,sizeof key,"记录-%d",i);
        EXPECT(reports_are(search(&t,key),(int[]){i+1},1));
    }
    EXPECT(reports_are(search(&t,"神农鼎"),(int[]){9,2,5},3));

    puts("  7/7 最长关键词、独立表与释放后重用");
    HashTable other;
    init_table(&other);
    memset(key,'x',KEY_CAP-1);
    key[KEY_CAP-1] = '\0';
    EXPECT(insert(&other,key,71) == 1 && insert(&other,"神农鼎",88) == 1);
    EXPECT(reports_are(search(&other,key),(int[]){71},1));
    EXPECT(!search(&t,key) && search(&t,"神农鼎") == head);
    clear_table(&other);
    clear_table(&t);
    EXPECT(!search(&t,"神农鼎") && insert(&t,"神农鼎",42) == 1);
    EXPECT(reports_are(search(&t,"神农鼎"),(int[]){42},1));
    clear_table(&t);
    return 1;
}

static const Test cases[] = {
    {15, "intel", "hash", test_intel},
};
const Suite intel_suite = {"intel", cases, sizeof cases/sizeof cases[0]};
