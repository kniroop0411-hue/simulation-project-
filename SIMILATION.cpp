#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ACCTS 100
#define NAME_LEN  64
#define LOGFILE   "bank_log.txt"

typedef struct {
    int id;
    char name[NAME_LEN];
    double bal;
    int used;
} Account;

Account queue_accts[MAX_ACCTS];
int q_front = 0;
int q_rear  = -1;
int q_count = 0;

int nextId = 1;

void log_msg(const char *s){
    FILE *f = fopen(LOGFILE, "a");
    if(!f) return;
    fprintf(f, "%s\n", s);
    fclose(f);
}

int queue_is_full(){ return q_count == MAX_ACCTS; }
int queue_is_empty(){ return q_count == 0; }

int enqueue_account(const Account *a){
    if(queue_is_full()) return 0;
    q_rear = (q_rear + 1) % MAX_ACCTS;
    queue_accts[q_rear] = *a;
    queue_accts[q_rear].used = 1;
    q_count++;
    return 1;
}

int dequeue_account(Account *out){
    if(queue_is_empty()) return 0;
    if(out) *out = queue_accts[q_front];
    queue_accts[q_front].used = 0;
    q_front = (q_front + 1) % MAX_ACCTS;
    q_count--;
    if(q_count == 0){
        q_front = 0; q_rear = -1;
    }
    return 1;
}

Account* find_acc(int id){
    if(queue_is_empty()) return NULL;
    for(int i = 0; i < q_count; ++i){
        int idx = (q_front + i) % MAX_ACCTS;
        if(queue_accts[idx].used && queue_accts[idx].id == id) return &queue_accts[idx];
    }
    return NULL;
}

int create_account(const char *name, double init){
    if(queue_is_full()) return -1;
    Account a;
    a.id = nextId++;
    strncpy(a.name, name, NAME_LEN-1);
    a.name[NAME_LEN-1] = '\0';
    a.bal = init;
    a.used = 1;
    if(!enqueue_account(&a)) return -1;
    char buf[256];
    snprintf(buf,sizeof(buf),"CREATE %d %s %.2f", a.id, a.name, a.bal);
    log_msg(buf);
    return a.id;
}

int deposit(int id, double amt){
    Account *a = find_acc(id);
    if(!a || amt <= 0.0) return 0;
    a->bal += amt;
    char buf[128];
    snprintf(buf,sizeof(buf),"DEPOSIT %d %.2f -> %.2f", id, amt, a->bal);
    log_msg(buf);
    return 1;
}

int withdraw(int id, double amt){
    Account *a = find_acc(id);
    if(!a || amt <= 0.0 || a->bal < amt) return 0;
    a->bal -= amt;
    char buf[128];
    snprintf(buf,sizeof(buf),"WITHDRAW %d %.2f -> %.2f", id, amt, a->bal);
    log_msg(buf);
    return 1;
}

int transfer(int from, int to, double amt){
    Account *A = find_acc(from);
    Account *B = find_acc(to);
    if(!A || !B || amt <= 0.0 || A->bal < amt) return 0;
    A->bal -= amt;
    B->bal += amt;
    char buf[192];
    snprintf(buf,sizeof(buf),"TRANSFER %d->%d %.2f | %d:%.2f %d:%.2f",
             from,to,amt, from,A->bal, to,B->bal);
    log_msg(buf);
    return 1;
}

void show_all(){
    printf("ID | Name                                | Balance\n");
    printf("---+-------------------------------------+----------\n");
    for(int i = 0; i < q_count; ++i){
        int idx = (q_front + i) % MAX_ACCTS;
        Account *a = &queue_accts[idx];
        if(a->used)
            printf("%2d | %-35s | %8.2f\n", a->id, a->name, a->bal);
    }
}

void read_line(char *buf, int n){
    if(!fgets(buf, n, stdin)) { buf[0] = '\0'; return; }
    size_t len = strlen(buf);
    if(len && buf[len-1] == '\n') buf[len-1] = '\0';
}

int main(void){
    FILE *f = fopen(LOGFILE,"w"); 
    if(f){ fprintf(f,"Bank log start\n"); fclose(f); }

    int ch;
    while(1){
        printf("\n1.Create 2.Deposit 3.Withdraw 4.Transfer 5.Show 6.Exit\nChoice: ");
        if(scanf("%d",&ch)!=1){
            int c; while((c=getchar())!=EOF && c!='\n');
            break;
        }
        int c = getchar();
        if(ch==1){
            char name[NAME_LEN];
            double init;
            printf("Name: ");
            read_line(name, NAME_LEN);
            if(name[0]=='\0'){ printf("Invalid name.\n"); continue; }
            printf("Initial deposit: ");
            if(scanf("%lf",&init)!=1){ printf("Invalid amount.\n"); int cc; while((cc=getchar())!=EOF && cc!='\n'); continue; }
            int id = create_account(name, init);
            if(id>0) printf("Account created. ID=%d\n", id);
            else printf("Create failed.\n");
            int cc; while((cc=getchar())!=EOF && cc!='\n');
        } else if(ch==2){
            int id; double amt;
            printf("ID: "); if(scanf("%d",&id)!=1){ printf("Bad ID.\n"); int cc; while((cc=getchar())!=EOF && cc!='\n'); continue; }
            printf("Amount: "); if(scanf("%lf",&amt)!=1){ printf("Bad amount.\n"); int cc; while((cc=getchar())!=EOF && cc!='\n'); continue; }
            printf(deposit(id,amt) ? "Deposited.\n" : "Deposit failed.\n");
            int cc; while((cc=getchar())!=EOF && cc!='\n');
        } else if(ch==3){
            int id; double amt;
            printf("ID: "); if(scanf("%d",&id)!=1){ printf("Bad ID.\n"); int cc; while((cc=getchar())!=EOF && cc!='\n'); continue; }
            printf("Amount: "); if(scanf("%lf",&amt)!=1){ printf("Bad amount.\n"); int cc; while((cc=getchar())!=EOF && cc!='\n'); continue; }
            printf(withdraw(id,amt) ? "Withdrawn.\n" : "Withdraw failed.\n");
            int cc; while((cc=getchar())!=EOF && cc!='\n');
        } else if(ch==4){
            int a,b; double amt;
            printf("From ID: "); if(scanf("%d",&a)!=1){ printf("Bad ID.\n"); int cc; while((cc=getchar())!=EOF && cc!='\n'); continue; }
            printf("To ID: "); if(scanf("%d",&b)!=1){ printf("Bad ID.\n"); int cc; while((cc=getchar())!=EOF && cc!='\n'); continue; }
            printf("Amount: "); if(scanf("%lf",&amt)!=1){ printf("Bad amount.\n"); int cc; while((cc=getchar())!=EOF && cc!='\n'); continue; }
            printf(transfer(a,b,amt) ? "Transferred.\n" : "Transfer failed.\n");
            int cc; while((cc=getchar())!=EOF && cc!='\n');
        } else if(ch==5){
            show_all();
        } else {
            break;
        }
    }

    printf("Goodbye.\n");
    return 0;
}
