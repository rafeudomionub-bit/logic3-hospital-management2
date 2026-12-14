#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define USERS_FILE "hms2_users.dat"
#define PATIENTS_FILE "hms2_patients.dat"
#define APPTS_FILE "hms2_appointments.dat"
#define BEDS_FILE "hms2_beds.dat"
#define RX_FILE "hms2_prescriptions.dat"
#define TESTS_FILE "hms2_tests.dat"
#define BILLS_FILE "hms2_bills.dat"
#define AUDIT_FILE "hms2_audit.log"
#define NAME_LEN 80
#define TEXT_LEN 240

enum { ADMIN=1, STAFF=2, DOCTOR=3, PATIENT=4 };

typedef struct {
    char username[40], password[40], name[NAME_LEN], patientId[24];
    int role, active, mustChange;
} Account;
typedef struct {
    char id[24], name[NAME_LEN], phone[24], gender[16];
    int age, active, admitted;
} Patient;
typedef struct {
    char id[24], patientId[24], doctor[40], date[16], time[16], status[20];
} Appointment;
typedef struct {
    char id[24], type[24], patientId[24];
    double dailyRate;
    int occupied;
} Bed;
typedef struct {
    char id[24], patientId[24], doctor[40], diagnosis[TEXT_LEN], medicine[TEXT_LEN], notes[TEXT_LEN], date[24];
} Prescription;
typedef struct {
    char id[24], patientId[24], doctor[40], testName[80], result[TEXT_LEN], status[20], date[24];
} MedicalTest;
typedef struct {
    char id[24], patientId[24], description[TEXT_LEN], amountText[32], date[24];
    double amount;
    int paid;
} Bill;

static void line(void){ puts("------------------------------------------------------------"); }
static void stamp(char *out,size_t n){ time_t t=time(NULL); struct tm *p=localtime(&t); if(p) strftime(out,n,"%Y-%m-%d %H:%M",p); else snprintf(out,n,"unknown"); }
static void input(const char *prompt,char *out,size_t n){
    size_t len; printf("%s",prompt);
    if(!fgets(out,(int)n,stdin)){ out[0]='\0'; return; }
    len=strlen(out); while(len && (out[len-1]=='\n'||out[len-1]=='\r')) out[--len]='\0';
}
static int number(const char *prompt,int lo,int hi){
    char b[64],extra; int v;
    for(;;){ input(prompt,b,sizeof b); if(sscanf(b,"%d %c",&v,&extra)==1 && v>=lo && v<=hi) return v; printf("Enter a number from %d to %d.\n",lo,hi); }
}
static double money(const char *prompt){
    char b[64],extra; double v;
    for(;;){ input(prompt,b,sizeof b); if(sscanf(b,"%lf %c",&v,&extra)==1 && v>=0) return v; puts("Enter a valid non-negative amount."); }
}
static int exists_file(const char *p){ FILE *f=fopen(p,"rb"); if(!f)return 0; fclose(f); return 1; }
static void audit(const Account *a,const char *action){
    FILE *f=fopen(AUDIT_FILE,"a"); char d[24]; if(!f)return; stamp(d,sizeof d);
    fprintf(f,"%s | %s | role=%d | %s\n",d,a?a->username:"SYSTEM",a?a->role:0,action); fclose(f);
}
static int account_exists(const char *u){ FILE *f=fopen(USERS_FILE,"rb"); Account a; if(!f)return 0; while(fread(&a,sizeof a,1,f)==1) if(!strcmp(a.username,u)){fclose(f);return 1;} fclose(f);return 0; }
static void seed_account(const char *u,const char *pw,const char *name,int role,const char *pid,int change){
    FILE *f; Account a; if(account_exists(u))return; memset(&a,0,sizeof a);
    snprintf(a.username,sizeof a.username,"%s",u); snprintf(a.password,sizeof a.password,"%s",pw);
    snprintf(a.name,sizeof a.name,"%s",name); snprintf(a.patientId,sizeof a.patientId,"%s",pid);
    a.role=role; a.active=1; a.mustChange=change;
    f=fopen(USERS_FILE,"ab"); if(f){fwrite(&a,sizeof a,1,f);fclose(f);}
}
static int patient_exists(const char *id){ FILE *f=fopen(PATIENTS_FILE,"rb"); Patient p; if(!f)return 0; while(fread(&p,sizeof p,1,f)==1)if(!strcmp(p.id,id)){fclose(f);return 1;} fclose(f);return 0; }
static void seed_data(void){
    seed_account("admin","1234","System Administrator",ADMIN,"",1);
    seed_account("kasrifreja","1234","Kasrif Reja",DOCTOR,"",0);
    seed_account("omiokhan","1234","Omio Khan",DOCTOR,"",0);
    seed_account("mariumkhanom","1234","Marium Khanom",PATIENT,"HMS-2026-0001",0);
    seed_account("nayemmir","1234","Nayem Mir",STAFF,"",0);
    if(!patient_exists("HMS-2026-0001")){
        Patient p; FILE *f; memset(&p,0,sizeof p); strcpy(p.id,"HMS-2026-0001");
        strcpy(p.name,"Marium Khanom"); strcpy(p.gender,"Not specified"); p.active=1;
        f=fopen(PATIENTS_FILE,"ab"); if(f){fwrite(&p,sizeof p,1,f);fclose(f);}
    }
    if(!exists_file(BEDS_FILE)){
        Bed b; FILE *f=fopen(BEDS_FILE,"wb"); if(f){memset(&b,0,sizeof b);strcpy(b.id,"GEN-101");strcpy(b.type,"General");b.dailyRate=800;fwrite(&b,sizeof b,1,f);
        memset(&b,0,sizeof b);strcpy(b.id,"CAB-01");strcpy(b.type,"Cabin");b.dailyRate=2500;fwrite(&b,sizeof b,1,f);
        memset(&b,0,sizeof b);strcpy(b.id,"ICU-01");strcpy(b.type,"ICU");b.dailyRate=5000;fwrite(&b,sizeof b,1,f);fclose(f);}
    }
}
static int save_account(const Account *a){ FILE *f=fopen(USERS_FILE,"ab"); int ok; if(!f)return 0;ok=fwrite(a,sizeof *a,1,f)==1;fclose(f);return ok; }
static int change_password(Account *a){
    char p1[40],p2[40]; input("New password: ",p1,sizeof p1); input("Confirm password: ",p2,sizeof p2);
    if(strlen(p1)<4 || strcmp(p1,p2)){puts("Passwords must match and contain at least 4 characters.");return 0;}
    FILE *f=fopen(USERS_FILE,"r+b"); Account x; int found=0;
    if(!f)return 0;
    while(fread(&x,sizeof x,1,f)==1)if(!strcmp(x.username,a->username)){
        strcpy(x.password,p1);x.mustChange=0;fseek(f,-(long)sizeof x,SEEK_CUR);fwrite(&x,sizeof x,1,f);*a=x;found=1;break;
    } fclose(f); if(found){audit(a,"Changed password");puts("Password changed.");}return found;
}
static int login(Account *out,int roleFilter){
    char u[40],p[40]; Account a; FILE *f;
    puts("\n=== LOGIN ===");input("Username or Patient ID: ",u,sizeof u);input("Password: ",p,sizeof p);
    f=fopen(USERS_FILE,"rb");if(!f){puts("No account database.");return 0;}
    while(fread(&a,sizeof a,1,f)==1){
        if(a.active && (!roleFilter || a.role==roleFilter) &&
           ((!strcmp(a.username,u)) || (a.role==PATIENT && !strcmp(a.patientId,u))) && !strcmp(a.password,p)){
            fclose(f);*out=a;
            if(a.mustChange){puts("Admin first login: password change is mandatory.");if(!change_password(out))return 0;}
            printf("Welcome, %s.\n",out->name);audit(out,"Successful login");return 1;
        }
    } fclose(f);puts("Invalid credentials.");return 0;
}
static int patient_name(const char *id,char *name,size_t n){
    FILE *f=fopen(PATIENTS_FILE,"rb");Patient p;if(!f)return 0;
    while(fread(&p,sizeof p,1,f)==1)if(!strcmp(p.id,id)){snprintf(name,n,"%s",p.name);fclose(f);return 1;}
    fclose(f);return 0;
}
static void register_patient(const Account *actor){
    Patient p; Account a; char u[40],pw[40],d[24]; FILE *f; int last=0;
    memset(&p,0,sizeof p); puts("\n=== REGISTER PATIENT ===");
    f=fopen(PATIENTS_FILE,"rb"); if(f){Patient x;while(fread(&x,sizeof x,1,f)==1){int y=0;if(sscanf(x.id,"HMS-%*d-%d",&y)==1&&y>last)last=y;}fclose(f);}
    snprintf(p.id,sizeof p.id,"HMS-%d-%04d",2026,last+1);
    input("Patient full name: ",p.name,sizeof p.name); if(!p.name[0]){puts("Name required.");return;}
    p.age=number("Age (0-120): ",0,120);input("Gender: ",p.gender,sizeof p.gender);input("Phone: ",p.phone,sizeof p.phone);p.active=1;
    f=fopen(PATIENTS_FILE,"ab");if(!f){puts("Cannot save patient.");return;}fwrite(&p,sizeof p,1,f);fclose(f);
    memset(&a,0,sizeof a);snprintf(a.name,sizeof a.name,"%s",p.name);snprintf(a.patientId,sizeof a.patientId,"%s",p.id);
    input("Patient username: ",u,sizeof u);if(!u[0]||account_exists(u)){puts("Username empty or already used. Patient record saved; create login later from admin.");audit(actor,"Registered patient without account");printf("Patient ID: %s\n",p.id);return;}
    input("Temporary password: ",pw,sizeof pw);if(strlen(pw)<4){puts("Password too short. Patient record saved without login.");printf("Patient ID: %s\n",p.id);return;}
    strcpy(a.username,u);strcpy(a.password,pw);a.role=PATIENT;a.active=1;
    if(save_account(&a))printf("Patient registered. Permanent Hospital ID: %s\n",p.id);else puts("Patient saved, but account creation failed.");
    audit(actor,"Registered patient");
}
static void list_patients(const Account *a,const char *only){
    FILE *f=fopen(PATIENTS_FILE,"rb");Patient p;char q[24];int c=0;
    if(!f){puts("No patients.");return;} if(a->role==DOCTOR){input("Enter exact Patient Hospital ID: ",q,sizeof q);if(!q[0]){fclose(f);puts("Patient ID is required for doctor lookup.");return;}}else if(!only){input("Patient ID (blank for all): ",q,sizeof q);}else snprintf(q,sizeof q,"%s",only);
    while(fread(&p,sizeof p,1,f)==1)if(p.active && (!q[0]||!strcmp(q,p.id))){printf("%s | %s | age %d | %s | phone %s | %s\n",p.id,p.name,p.age,p.gender,p.phone,p.admitted?"Admitted":"Not admitted");c++;}
    fclose(f);if(!c)puts("No matching patient record.");
}
static int doctor_exists(const char *u){FILE *f=fopen(USERS_FILE,"rb");Account a;if(!f)return 0;while(fread(&a,sizeof a,1,f)==1)if(a.active&&a.role==DOCTOR&&!strcmp(a.username,u)){fclose(f);return 1;}fclose(f);return 0;}
static void book_appointment(const Account *actor,const char *patientId){
    Appointment a;char name[NAME_LEN];FILE *f;
    memset(&a,0,sizeof a);strcpy(a.patientId,patientId);
    if(!patient_name(patientId,name,sizeof name)){puts("Patient ID not found.");return;}
    input("Doctor username (kasrifreja / omiokhan): ",a.doctor,sizeof a.doctor);if(!doctor_exists(a.doctor)){puts("Doctor account not found.");return;}
    input("Date (YYYY-MM-DD): ",a.date,sizeof a.date);input("Time (e.g. 10:30): ",a.time,sizeof a.time);
    snprintf(a.id,sizeof a.id,"APT-%ld",(long)time(NULL));strcpy(a.status,"Scheduled");
    f=fopen(APPTS_FILE,"ab");if(!f){puts("Cannot save appointment.");return;}fwrite(&a,sizeof a,1,f);fclose(f);
    printf("Appointment booked: %s for %s with %s.\n",a.id,patientId,a.doctor);audit(actor,"Booked appointment");
}
static void view_appointments(const Account *a){
    FILE *f=fopen(APPTS_FILE,"rb");Appointment x;int c=0;if(!f){puts("No appointments.");return;}
    while(fread(&x,sizeof x,1,f)==1)if(a->role==ADMIN||a->role==STAFF||(a->role==DOCTOR&&!strcmp(a->username,x.doctor))||(a->role==PATIENT&&!strcmp(a->patientId,x.patientId))){
        printf("%s | patient %s | doctor %s | %s %s | %s\n",x.id,x.patientId,x.doctor,x.date,x.time,x.status);c++;
    }fclose(f);if(!c)puts("No appointments for this account.");
}
static void prescription(const Account *a){
    Prescription r;FILE *f;char name[NAME_LEN];memset(&r,0,sizeof r);
    if(a->role==PATIENT)strcpy(r.patientId,a->patientId);else input("Patient Hospital ID: ",r.patientId,sizeof r.patientId);
    if(!patient_name(r.patientId,name,sizeof name)){puts("Patient not found.");return;}
    strcpy(r.doctor,a->username);input("Diagnosis: ",r.diagnosis,sizeof r.diagnosis);input("Prescription / medicines: ",r.medicine,sizeof r.medicine);input("Advice / notes: ",r.notes,sizeof r.notes);
    stamp(r.date,sizeof r.date);snprintf(r.id,sizeof r.id,"RX-%ld",(long)time(NULL));
    f=fopen(RX_FILE,"ab");if(!f){puts("Cannot save prescription.");return;}fwrite(&r,sizeof r,1,f);fclose(f);audit(a,"Created prescription");puts("Prescription saved.");
}
static void view_prescriptions(const Account *a){
    FILE *f=fopen(RX_FILE,"rb");Prescription r;int c=0;if(!f){puts("No prescriptions.");return;}
    while(fread(&r,sizeof r,1,f)==1)if(a->role==ADMIN||a->role==STAFF||(a->role==DOCTOR&&!strcmp(a->username,r.doctor))||(a->role==PATIENT&&!strcmp(a->patientId,r.patientId))){
        printf("%s | patient %s | doctor %s | %s\nDiagnosis: %s\nMedicine: %s\nAdvice: %s\n",r.id,r.patientId,r.doctor,r.date,r.diagnosis,r.medicine,r.notes);c++;
    }fclose(f);if(!c)puts("No prescriptions for this account.");
}
static void test_request(const Account *a){
    MedicalTest t;FILE *f;char n[NAME_LEN];memset(&t,0,sizeof t);
    if(a->role==PATIENT)strcpy(t.patientId,a->patientId);else input("Patient Hospital ID: ",t.patientId,sizeof t.patientId);
    if(!patient_name(t.patientId,n,sizeof n)){puts("Patient not found.");return;}
    if(a->role==PATIENT){input("Preferred doctor username: ",t.doctor,sizeof t.doctor);if(!doctor_exists(t.doctor)){puts("Doctor account not found.");return;}}else strcpy(t.doctor,a->username);input("Test name: ",t.testName,sizeof t.testName);if(!t.testName[0])return;
    strcpy(t.status,"Requested");stamp(t.date,sizeof t.date);snprintf(t.id,sizeof t.id,"TEST-%ld",(long)time(NULL));
    f=fopen(TESTS_FILE,"ab");if(!f){puts("Cannot save test request.");return;}fwrite(&t,sizeof t,1,f);fclose(f);audit(a,"Requested medical test");puts("Test request saved.");
}
static void test_result(const Account *a){
    char id[24];FILE *f=fopen(TESTS_FILE,"r+b");MedicalTest t;int ok=0;if(!f){puts("No test requests.");return;}
    input("Test request ID: ",id,sizeof id);
    while(fread(&t,sizeof t,1,f)==1)if(!strcmp(t.id,id) && (a->role==ADMIN || a->role==STAFF || (a->role==DOCTOR && !strcmp(a->username,t.doctor)))){
        input("Result: ",t.result,sizeof t.result);strcpy(t.status,"Completed");stamp(t.date,sizeof t.date);
        fseek(f,-(long)sizeof t,SEEK_CUR);fwrite(&t,sizeof t,1,f);ok=1;break;
    }fclose(f);if(ok){audit(a,"Entered medical test result");puts("Result saved.");}else puts("Test ID not found.");
}
static void view_tests(const Account *a){
    FILE *f=fopen(TESTS_FILE,"rb");MedicalTest t;int c=0;if(!f){puts("No test records.");return;}
    while(fread(&t,sizeof t,1,f)==1)if(a->role==ADMIN||a->role==STAFF||(a->role==DOCTOR&&!strcmp(a->username,t.doctor))||(a->role==PATIENT&&!strcmp(a->patientId,t.patientId))){
        printf("%s | patient %s | %s | %s | %s\nResult: %s\n",t.id,t.patientId,t.testName,t.status,t.date,t.result);c++;
    }fclose(f);if(!c)puts("No test records for this account.");
}
static void beds(const Account *a,int action){
    FILE *f=fopen(BEDS_FILE,action?"r+b":"rb");Bed b;int c=0;if(!f){puts("Bed file unavailable.");return;}
    if(action){char bid[24],pid[24];input("Bed ID: ",bid,sizeof bid);input("Patient ID: ",pid,sizeof pid);
        if(!patient_exists(pid)){puts("Patient ID not found.");fclose(f);return;}
        while(fread(&b,sizeof b,1,f)==1)if(!strcmp(b.id,bid)){if(b.occupied){puts("Bed already occupied.");break;}b.occupied=1;strcpy(b.patientId,pid);fseek(f,-(long)sizeof b,SEEK_CUR);fwrite(&b,sizeof b,1,f);printf("Allocated %s to %s.\n",bid,pid);audit(a,"Allocated bed");c=1;break;}
        fclose(f);if(!c)puts("Available bed ID not found.");return;
    }
    while(fread(&b,sizeof b,1,f)==1){printf("%s | %s | rate %.2f | %s",b.id,b.type,b.dailyRate,b.occupied?"OCCUPIED":"AVAILABLE");if(b.occupied)printf(" | %s",b.patientId);putchar('\n');c++;}fclose(f);if(!c)puts("No beds configured.");
}
static void release_bed(const Account *a){
    char pid[24];FILE *f=fopen(BEDS_FILE,"r+b");Bed b;int ok=0;if(!f)return;input("Patient ID to discharge: ",pid,sizeof pid);
    while(fread(&b,sizeof b,1,f)==1)if(b.occupied&&!strcmp(b.patientId,pid)){b.occupied=0;b.patientId[0]=0;fseek(f,-(long)sizeof b,SEEK_CUR);fwrite(&b,sizeof b,1,f);ok=1;break;}
    fclose(f);if(ok){audit(a,"Discharged patient and released bed");puts("Bed released.");}else puts("No active bed found for this patient.");
}
static void add_bed(const Account *a){
    Bed b;FILE *f;memset(&b,0,sizeof b);input("New bed ID: ",b.id,sizeof b.id);input("Type (General/Cabin/ICU): ",b.type,sizeof b.type);b.dailyRate=money("Daily rate: ");
    if(!b.id[0]||!b.type[0])return;f=fopen(BEDS_FILE,"ab");if(!f)return;fwrite(&b,sizeof b,1,f);fclose(f);audit(a,"Added bed");puts("Bed added.");
}
static void make_bill(const Account *a){
    Bill b;FILE *f;char n[NAME_LEN];memset(&b,0,sizeof b);if(a->role==PATIENT)strcpy(b.patientId,a->patientId);else input("Patient ID: ",b.patientId,sizeof b.patientId);
    if(!patient_name(b.patientId,n,sizeof n)){puts("Patient not found.");return;}
    input("Bill description: ",b.description,sizeof b.description);b.amount=money("Amount: ");snprintf(b.id,sizeof b.id,"BILL-%ld",(long)time(NULL));stamp(b.date,sizeof b.date);
    f=fopen(BILLS_FILE,"ab");if(!f)return;fwrite(&b,sizeof b,1,f);fclose(f);audit(a,"Generated bill");printf("Bill %s total %.2f\n",b.id,b.amount);
}
static void view_bills(const Account *a){
    FILE *f=fopen(BILLS_FILE,"rb");Bill b;int c=0;if(!f){puts("No bills.");return;}
    while(fread(&b,sizeof b,1,f)==1)if(a->role==ADMIN||a->role==STAFF||(a->role==PATIENT&&!strcmp(a->patientId,b.patientId))){
        printf("%s | %s | %s | %.2f | %s\n",b.id,b.patientId,b.description,b.amount,b.paid?"PAID":"UNPAID");c++;
    }fclose(f);if(!c)puts("No bills for this account.");
}
static void create_staff_or_doctor(const Account *actor,int role){
    Account a;memset(&a,0,sizeof a);a.role=role;a.active=1;
    input("Full name: ",a.name,sizeof a.name);input("Username: ",a.username,sizeof a.username);input("Temporary password: ",a.password,sizeof a.password);
    if(!a.name[0]||!a.username[0]||strlen(a.password)<4||account_exists(a.username)){puts("Invalid or duplicate account details.");return;}
    if(save_account(&a)){audit(actor,role==DOCTOR?"Created doctor account":"Created staff account");puts("Account created.");}else puts("Could not save account.");
}
static void deactivate_account(const Account *actor){
    char username[40]; FILE *f=fopen(USERS_FILE,"r+b"); Account x; int ok=0;
    if(!f){puts("Account database unavailable.");return;}
    input("Username to deactivate: ",username,sizeof username);
    if(!strcmp(username,actor->username)){fclose(f);puts("You cannot deactivate your own active admin session.");return;}
    while(fread(&x,sizeof x,1,f)==1)if(!strcmp(x.username,username)){
        if(!x.active){puts("Account is already inactive.");break;}
        x.active=0;fseek(f,-(long)sizeof x,SEEK_CUR);fwrite(&x,sizeof x,1,f);ok=1;break;
    }
    fclose(f);if(ok){audit(actor,"Deactivated account");puts("Account deactivated.");}else if(!ok)puts("Username not found.");
}
static void account_list(const Account *actor){
    FILE *f=fopen(USERS_FILE,"rb");Account a;if(!f)return;
    while(fread(&a,sizeof a,1,f)==1)printf("%-16s | %-24s | role %d | %s\n",a.username,a.name,a.role,a.active?"Active":"Inactive");
    fclose(f);audit(actor,"Viewed account list");
}
static void admin_menu(Account *a){
    int c;do{line();puts("ADMIN CONTROL PANEL");puts("1 Add staff  2 Add doctor  3 List accounts  4 Register patient");puts("5 View patients  6 View appointments  7 Beds  8 Add bed");puts("9 Allocate bed  10 Discharge/release bed  11 Prescriptions");puts("12 Test records  13 Enter test result  14 Bills  15 Generate bill  16 Deactivate account  0 Logout");
        c=number("Choice: ",0,16);switch(c){
        case 1:create_staff_or_doctor(a,STAFF);break;case 2:create_staff_or_doctor(a,DOCTOR);break;case 3:account_list(a);break;case 4:register_patient(a);break;
        case 5:list_patients(a,NULL);break;case 6:view_appointments(a);break;case 7:beds(a,0);break;case 8:add_bed(a);break;case 9:beds(a,1);break;case 10:release_bed(a);break;
        case 11:view_prescriptions(a);break;case 12:view_tests(a);break;case 13:test_result(a);break;case 14:view_bills(a);break;case 15:make_bill(a);break;case 16:deactivate_account(a);break;
        }}while(c);
}
static void staff_menu(Account *a){
    int c;do{line();puts("STAFF PANEL");puts("1 Register patient  2 Search/list patient  3 Book appointment  4 View appointments");puts("5 View beds  6 Allocate bed  7 Discharge/release bed  8 Generate bill  9 View bills  0 Logout");
        c=number("Choice: ",0,9);switch(c){case 1:register_patient(a);break;case 2:list_patients(a,NULL);break;case 3:{char id[24];input("Patient ID: ",id,sizeof id);book_appointment(a,id);break;}case 4:view_appointments(a);break;case 5:beds(a,0);break;case 6:beds(a,1);break;case 7:release_bed(a);break;case 8:make_bill(a);break;case 9:view_bills(a);break;}}while(c);
}
static void doctor_menu(Account *a){
    int c;do{line();puts("DOCTOR PANEL");puts("1 My appointments  2 Find patient by ID  3 Write prescription");puts("4 View prescriptions  5 Request medical test  6 View test results  7 Enter test result  0 Logout");
        c=number("Choice: ",0,7);switch(c){case 1:view_appointments(a);break;case 2:list_patients(a,NULL);break;case 3:prescription(a);break;case 4:view_prescriptions(a);break;case 5:test_request(a);break;case 6:view_tests(a);break;case 7:test_result(a);break;}}while(c);
}
static void patient_menu(Account *a){
    int c;do{line();printf("PATIENT PORTAL - %s (%s)\n",a->name,a->patientId);puts("1 Book appointment  2 My appointments  3 My prescriptions");puts("4 Request test  5 My test results  6 My bills  7 Bed availability  0 Logout");
        c=number("Choice: ",0,7);switch(c){case 1:book_appointment(a,a->patientId);break;case 2:view_appointments(a);break;case 3:view_prescriptions(a);break;case 4:test_request(a);break;case 5:view_tests(a);break;case 6:view_bills(a);break;case 7:beds(a,0);break;}}while(c);
}
int main(void){
    Account a;int c;seed_data();
    for(;;){line();puts("LOGIC 3 - HOSPITAL MANAGEMENT SYSTEM");puts("1 Admin Login  2 Staff Login  3 Doctor Login  4 Patient Login  0 Exit");
        c=number("Select: ",0,4);if(!c)break;
        if(login(&a,c==1?ADMIN:c==2?STAFF:c==3?DOCTOR:PATIENT)){
            switch(a.role){case ADMIN:admin_menu(&a);break;case STAFF:staff_menu(&a);break;case DOCTOR:doctor_menu(&a);break;case PATIENT:patient_menu(&a);break;}
            audit(&a,"Logout");
        }
    }puts("Goodbye.");return 0;
}
