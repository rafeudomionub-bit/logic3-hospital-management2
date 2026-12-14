#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "structs.h"

#ifndef FILE_DOCTORS
#define FILE_DOCTORS "doctors.dat"
#endif

#ifndef FILE_BEDS
#define FILE_BEDS "beds.dat"
#endif

#ifndef FILE_BILLS
#define FILE_BILLS "bills.dat"
#endif

typedef struct {
    char id[32];
    char name[100];
    char specialization[100];
    char schedule[120];
    char room[32];
} AdmissionDoctorRecord;

typedef struct {
    char bedId[32];
    char wardType[40];
    int isOccupied;
    char patientId[32];
} AdmissionBedRecord;

typedef struct {
    char patientId[32];
    int days;
    double dailyCharge;
    double medicineCharge;
    double doctorFee;
    double totalBill;
} PatientBillRecord;

static void trim_nl_ab(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[--n] = '\0';
    }
}

static void read_line_ab(const char *prompt, char *buf, size_t sz) {
    printf("%s", prompt);
    if (fgets(buf, (int)sz, stdin) != NULL) {
        trim_nl_ab(buf);
    } else if (sz > 0) {
        buf[0] = '\0';
    }
}

static int read_int_ab(const char *prompt, int lo, int hi) {
    char line[64];
    int v;
    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof(line), stdin) != NULL && sscanf(line, "%d", &v) == 1) {
            if (v >= lo && v <= hi) {
                return v;
            }
        }
        printf("Invalid input! Enter a number between %d and %d.\n", lo, hi);
    }
}

static double read_double_ab(const char *prompt) {
    char line[64];
    double v;
    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof(line), stdin) != NULL && sscanf(line, "%lf", &v) == 1 && v >= 0.0) {
            return v;
        }
        printf("Invalid amount! Enter a non-negative number.\n");
    }
}

void add_doctor(void) {
    AdmissionDoctorRecord doc;
    memset(&doc, 0, sizeof(AdmissionDoctorRecord));

    printf("\n=== ADD DOCTOR ===\n");
    read_line_ab("Enter Doctor ID: ", doc.id, sizeof(doc.id));
    read_line_ab("Enter Doctor Name: ", doc.name, sizeof(doc.name));
    read_line_ab("Enter Specialization: ", doc.specialization, sizeof(doc.specialization));
    read_line_ab("Enter Room No: ", doc.room, sizeof(doc.room));
    read_line_ab("Enter Schedule (e.g. Sun-Thu 9AM-2PM): ", doc.schedule, sizeof(doc.schedule));

    if (strlen(doc.id) == 0 || strlen(doc.name) == 0) {
        printf("Error: Doctor ID and Name are required.\n");
        return;
    }

    FILE *fp = fopen(FILE_DOCTORS, "ab");
    if (!fp) {
        printf("Error: Cannot open %s for writing.\n", FILE_DOCTORS);
        return;
    }

    if (fwrite(&doc, sizeof(AdmissionDoctorRecord), 1, fp) == 1) {
        printf("Doctor added successfully! (Dr. %s | ID: %s)\n", doc.name, doc.id);
    } else {
        printf("Error: Failed to save doctor record.\n");
    }

    fclose(fp);
}

void setup_ward_beds(void) {
    int count = read_int_ab("\nHow many beds to add? (1-50): ", 1, 50);

    FILE *fp = fopen(FILE_BEDS, "ab");
    if (!fp) {
        printf("Error: Cannot open %s for writing.\n", FILE_BEDS);
        return;
    }

    for (int i = 0; i < count; i++) {
        AdmissionBedRecord bed;
        memset(&bed, 0, sizeof(AdmissionBedRecord));
        printf("\n--- Bed #%d ---\n", i + 1);
        read_line_ab("Enter Bed ID (e.g. W-101 / ICU-01): ", bed.bedId, sizeof(bed.bedId));
        read_line_ab("Enter Type (Ward / Cabin / ICU): ", bed.wardType, sizeof(bed.wardType));
        bed.isOccupied = 0;
        bed.patientId[0] = '\0';

        if (strlen(bed.bedId) > 0) {
            if (strlen(bed.wardType) == 0) {
                snprintf(bed.wardType, sizeof(bed.wardType), "Ward");
            }
            fwrite(&bed, sizeof(AdmissionBedRecord), 1, fp);
        }
    }

    fclose(fp);
    printf("Bed setup completed!\n");
}

void allocate_bed(void) {
    char targetBed[32];
    char pid[32];

    printf("\n=== ALLOCATE BED ===\n");
    read_line_ab("Enter Bed ID to allocate: ", targetBed, sizeof(targetBed));
    read_line_ab("Enter Patient ID: ", pid, sizeof(pid));

    if (strlen(targetBed) == 0 || strlen(pid) == 0) {
        printf("Bed ID and Patient ID are required.\n");
        return;
    }

    FILE *fp = fopen(FILE_BEDS, "r+b");
    if (!fp) {
        printf("No bed records found. Please setup beds first.\n");
        return;
    }

    AdmissionBedRecord bed;
    int found = 0;
    while (fread(&bed, sizeof(AdmissionBedRecord), 1, fp) == 1) {
        if (strcmp(bed.bedId, targetBed) == 0) {
            found = 1;
            if (bed.isOccupied) {
                printf("Bed %s is already occupied by Patient %s.\n", bed.bedId, bed.patientId);
            } else {
                bed.isOccupied = 1;
                snprintf(bed.patientId, sizeof(bed.patientId), "%s", pid);
                fseek(fp, -(long)sizeof(AdmissionBedRecord), SEEK_CUR);
                fwrite(&bed, sizeof(AdmissionBedRecord), 1, fp);
                printf("Bed %s (%s) allocated to Patient %s.\n", bed.bedId, bed.wardType, pid);
            }
            break;
        }
    }

    fclose(fp);
    if (!found) {
        printf("Bed ID '%s' not found.\n", targetBed);
    }
}

void generate_patient_bill(void) {
    PatientBillRecord bill;
    memset(&bill, 0, sizeof(PatientBillRecord));

    printf("\n=== GENERATE PATIENT BILL ===\n");
    read_line_ab("Enter Patient ID: ", bill.patientId, sizeof(bill.patientId));
    if (strlen(bill.patientId) == 0) {
        printf("Patient ID cannot be empty.\n");
        return;
    }

    bill.days = read_int_ab("Enter Number of Days: ", 0, 3650);
    bill.dailyCharge = read_double_ab("Enter Daily Bed/Room Charge: ");
    bill.medicineCharge = read_double_ab("Enter Medicine / Lab Charge: ");
    bill.doctorFee = read_double_ab("Enter Doctor Consultation Fee: ");

    bill.totalBill = (bill.days * bill.dailyCharge) + bill.medicineCharge + bill.doctorFee;

    FILE *fp = fopen(FILE_BILLS, "ab");
    if (fp) {
        fwrite(&bill, sizeof(PatientBillRecord), 1, fp);
        fclose(fp);
    }

    printf("\n----------------------------------------\n");
    printf("Patient ID      : %s\n", bill.patientId);
    printf("Stay Charge     : %.2f (%d days x %.2f)\n",
           bill.days * bill.dailyCharge, bill.days, bill.dailyCharge);
    printf("Medicine / Lab  : %.2f\n", bill.medicineCharge);
    printf("Doctor Fee      : %.2f\n", bill.doctorFee);
    printf("TOTAL BILL      : %.2f\n", bill.totalBill);
    printf("----------------------------------------\n");
}

void discharge_patient(void) {
    char pid[32];
    printf("\n=== DISCHARGE PATIENT ===\n");
    read_line_ab("Enter Patient ID to discharge: ", pid, sizeof(pid));
    if (strlen(pid) == 0) {
        printf("Patient ID cannot be empty.\n");
        return;
    }

    FILE *fp = fopen(FILE_BEDS, "r+b");
    if (!fp) {
        printf("No bed records found.\n");
        return;
    }

    AdmissionBedRecord bed;
    int released = 0;
    while (fread(&bed, sizeof(AdmissionBedRecord), 1, fp) == 1) {
        if (bed.isOccupied && strcmp(bed.patientId, pid) == 0) {
            bed.isOccupied = 0;
            bed.patientId[0] = '\0';
            fseek(fp, -(long)sizeof(AdmissionBedRecord), SEEK_CUR);
            fwrite(&bed, sizeof(AdmissionBedRecord), 1, fp);
            released = 1;
            printf("Patient %s discharged and Bed %s is now AVAILABLE.\n", pid, bed.bedId);
            break;
        }
    }

    fclose(fp);
    if (!released) {
        printf("No active bed allocation found for Patient ID '%s'.\n", pid);
    }
}
