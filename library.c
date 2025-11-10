/* library_system.c
   Simple Library Management System (file-based)
   Compile: gcc library_system.c -o library_system
   Run: ./library_system
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define FILENAME "library.dat"
#define MAX_TITLE 100
#define MAX_AUTHOR 60
#define MAX_BORROWER 60

typedef struct {
    int id;                         // unique book id
    char title[MAX_TITLE];
    char author[MAX_AUTHOR];
    int copies;                     // total available copies
    int issued;                     // number of copies issued
    int is_issued;                  // 0 = no borrower info stored in record, 1 = has borrower info (if you want single-copy borrower info)
    char borrower[MAX_BORROWER];    // name of borrower (simple approach: stores only last borrower)
    char issue_date[20];            // issue date string "YYYY-MM-DD"
} Book;

/* Utility: get current date as YYYY-MM-DD into buf (buf should be >= 11 bytes) */
void current_date_str(char *buf, size_t len) {
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    if (tm && buf && len >= 11) {
        snprintf(buf, len, "%04d-%02d-%02d", tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday);
    } else if (buf && len > 0) {
        buf[0] = '\0';
    }
}

/* Read a line of input into buffer (fgets wrapper) */
void read_line(char *buffer, size_t size) {
    if (!fgets(buffer, (int)size, stdin)) {
        buffer[0] = '\0';
        return;
    }
    buffer[strcspn(buffer, "\n")] = 0; // strip newline
}

/* Check if a book id already exists. Returns 1 if exists, 0 if not. */
int book_exists(int id) {
    FILE *fp = fopen(FILENAME, "rb");
    if (!fp) return 0;
    Book b;
    int found = 0;
    while (fread(&b, sizeof(Book), 1, fp) == 1) {
        if (b.id == id) { found = 1; break; }
    }
    fclose(fp);
    return found;
}

/* Add a new book */
void add_book() {
    Book b;
    printf("Enter book id (integer): ");
    if (scanf("%d", &b.id) != 1) { printf("Invalid id.\n"); while (getchar() != '\n'); return; }
    while (getchar() != '\n'); // flush newline

    if (book_exists(b.id)) { printf("Book with id %d already exists.\n", b.id); return; }

    printf("Enter title: "); read_line(b.title, sizeof(b.title));
    printf("Enter author: "); read_line(b.author, sizeof(b.author));
    printf("Enter number of copies: ");
    if (scanf("%d", &b.copies) != 1 || b.copies < 0) { printf("Invalid copies.\n"); while (getchar() != '\n'); return; }
    b.issued = 0;
    b.is_issued = 0;
    b.borrower[0] = '\0';
    b.issue_date[0] = '\0';
    while (getchar() != '\n');

    FILE *fp = fopen(FILENAME, "ab");
    if (!fp) { perror("Unable to open file to add"); return; }
    fwrite(&b, sizeof(Book), 1, fp);
    fclose(fp);
    printf("Book added successfully.\n");
}

/* List all books */
void list_books() {
    FILE *fp = fopen(FILENAME, "rb");
    if (!fp) { printf("No data found (file not present).\n"); return; }
    Book b;
    printf("\n%-6s %-30s %-20s %-7s %-7s %-12s %-10s\n", "ID", "Title", "Author", "Copies", "Issued", "Borrower", "IssueDate");
    printf("-------------------------------------------------------------------------------------------------\n");
    while (fread(&b, sizeof(Book), 1, fp) == 1) {
        printf("%-6d %-30s %-20s %-7d %-7d %-12s %-10s\n",
               b.id, b.title, b.author, b.copies, b.issued,
               b.is_issued ? b.borrower : "-", b.is_issued ? b.issue_date : "-");
    }
    fclose(fp);
}

/* Find and display a book by id */
void search_book() {
    int id;
    printf("Enter book id to search: ");
    if (scanf("%d", &id) != 1) { printf("Invalid id.\n"); while (getchar() != '\n'); return; }
    while (getchar() != '\n');
    FILE *fp = fopen(FILENAME, "rb");
    if (!fp) { printf("No data found.\n"); return; }
    Book b; int found = 0;
    while (fread(&b, sizeof(Book), 1, fp) == 1) {
        if (b.id == id) {
            found = 1;
            printf("\nFound book:\n");
            printf("ID: %d\nTitle: %s\nAuthor: %s\nCopies: %d\nIssued: %d\n",
                   b.id, b.title, b.author, b.copies, b.issued);
            if (b.is_issued) printf("Borrower: %s\nIssue Date: %s\n", b.borrower, b.issue_date);
            else printf("Borrower: -\n");
            break;
        }
    }
    if (!found) printf("Book with id %d not found.\n", id);
    fclose(fp);
}

/* Update a book's title/author/copies */
void update_book() {
    int id;
    printf("Enter book id to update: ");
    if (scanf("%d", &id) != 1) { printf("Invalid id.\n"); while (getchar() != '\n'); return; }
    while (getchar() != '\n');

    FILE *fp = fopen(FILENAME, "r+b");
    if (!fp) { printf("No data file.\n"); return; }
    Book b; int found = 0;
    while (fread(&b, sizeof(Book), 1, fp) == 1) {
        if (b.id == id) {
            found = 1;
            printf("Current title: %s\nEnter new title (leave empty to keep): ", b.title);
            char tmp[MAX_TITLE]; read_line(tmp, sizeof(tmp));
            if (strlen(tmp) > 0) strncpy(b.title, tmp, sizeof(b.title));

            printf("Current author: %s\nEnter new author (leave empty to keep): ", b.author);
            read_line(tmp, sizeof(tmp));
            if (strlen(tmp) > 0) strncpy(b.author, tmp, sizeof(b.author));

            printf("Current copies: %d\nEnter new copies (-1 to keep): ", b.copies);
            int new_copies;
            if (scanf("%d", &new_copies) == 1) {
                if (new_copies >= 0) b.copies = new_copies;
            } else {
                while (getchar() != '\n');
            }

            fseek(fp, - (long)sizeof(Book), SEEK_CUR);
            fwrite(&b, sizeof(Book), 1, fp);
            printf("Book updated.\n");
            break;
        }
    }
    if (!found) printf("Book with id %d not found.\n", id);
    fclose(fp);
}

/* Delete a book by id (rewrites file without that record) */
void delete_book() {
    int id;
    printf("Enter book id to delete: ");
    if (scanf("%d", &id) != 1) { printf("Invalid id.\n"); while (getchar() != '\n'); return; }
    while (getchar() != '\n');

    FILE *fp = fopen(FILENAME, "rb");
    if (!fp) { printf("No data file.\n"); return; }
    FILE *tmp = fopen("temp.dat", "wb");
    if (!tmp) { perror("temp file"); fclose(fp); return; }

    Book b; int found = 0;
    while (fread(&b, sizeof(Book), 1, fp) == 1) {
        if (b.id == id) { found = 1; continue; }
        fwrite(&b, sizeof(Book), 1, tmp);
    }
    fclose(fp); fclose(tmp);
    remove(FILENAME);
    rename("temp.dat", FILENAME);
    if (found) printf("Book %d deleted.\n", id);
    else printf("Book %d not found.\n", id);
}

/* Issue a book to a borrower */
void issue_book() {
    int id;
    printf("Enter book id to issue: ");
    if (scanf("%d", &id) != 1) { printf("Invalid id.\n"); while (getchar() != '\n'); return; }
    while (getchar() != '\n');

    FILE *fp = fopen(FILENAME, "r+b");
    if (!fp) { printf("No data file.\n"); return; }
    Book b; int found = 0;
    while (fread(&b, sizeof(Book), 1, fp) == 1) {
        if (b.id == id) {
            found = 1;
            int available = b.copies - b.issued;
            if (available <= 0) { printf("No copies available to issue.\n"); break; }

            char borrower[MAX_BORROWER];
            printf("Enter borrower name: "); read_line(borrower, sizeof(borrower));
            if (strlen(borrower) == 0) { printf("Borrower name cannot be empty.\n"); break; }

            // update record
            b.issued += 1;
            b.is_issued = 1;
            strncpy(b.borrower, borrower, sizeof(b.borrower));
            current_date_str(b.issue_date, sizeof(b.issue_date));

            fseek(fp, - (long)sizeof(Book), SEEK_CUR);
            fwrite(&b, sizeof(Book), 1, fp);
            printf("Book issued to %s on %s. Copies left: %d\n", b.borrower, b.issue_date, b.copies - b.issued);
            break;
        }
    }
    if (!found) printf("Book %d not found.\n", id);
    fclose(fp);
}

/* Return a book by id */
void return_book() {
    int id;
    printf("Enter book id to return: ");
    if (scanf("%d", &id) != 1) { printf("Invalid id.\n"); while (getchar() != '\n'); return; }
    while (getchar() != '\n');

    FILE *fp = fopen(FILENAME, "r+b");
    if (!fp) { printf("No data file.\n"); return; }
    Book b; int found = 0;
    while (fread(&b, sizeof(Book), 1, fp) == 1) {
        if (b.id == id) {
            found = 1;
            if (b.issued <= 0) { printf("No issued copies recorded for this book.\n"); break; }

            b.issued -= 1;
            // clear borrower info if no issued copies remain (simple bookkeeping)
            if (b.issued == 0) {
                b.is_issued = 0;
                b.borrower[0] = '\0';
                b.issue_date[0] = '\0';
            }

            fseek(fp, - (long)sizeof(Book), SEEK_CUR);
            fwrite(&b, sizeof(Book), 1, fp);
            printf("Book returned. Copies available now: %d\n", b.copies - b.issued);
            break;
        }
    }
    if (!found) printf("Book %d not found.\n", id);
    fclose(fp);
}

/* Simple menu */
void menu() {
    printf("\n==== Library Management System ====\n");
    printf("1. Add Book\n");
    printf("2. List Books\n");
    printf("3. Search Book by ID\n");
    printf("4. Update Book\n");
    printf("5. Delete Book\n");
    printf("6. Issue Book\n");
    printf("7. Return Book\n");
    printf("0. Exit\n");
    printf("Enter choice: ");
}

int main() {
    int choice;
    do {
        menu();
        if (scanf("%d", &choice) != 1) {
            printf("Invalid input.\n");
            while (getchar() != '\n');
            continue;
        }
        while (getchar() != '\n'); // flush newline after numeric input
        switch (choice) {
            case 1: add_book(); break;
            case 2: list_books(); break;
            case 3: search_book(); break;
            case 4: update_book(); break;
            case 5: delete_book(); break;
            case 6: issue_book(); break;
            case 7: return_book(); break;
            case 0: printf("Exiting. Goodbye!\n"); break;
            default: printf("Invalid choice.\n");
        }
    } while (choice != 0);

    return 0;
}

