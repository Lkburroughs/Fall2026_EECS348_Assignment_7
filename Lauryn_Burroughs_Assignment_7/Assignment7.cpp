/* EECS 348 Assignment 7 - Assignment7.cpp
 * Author: Lauryn Burroughs 
 * Revision date: December 1, 2026
 * Description: Creates five Assignment 7 MySQL tables, runs 12 queries and prints results.
 * Inputs: KU MySQL username and password entered at runtime and embedded records from Assignment7SQLTables.zip.
 * Outputs: Numbered query descriptions and formatted result tables, or error messages.
 * Sources/collaborators: Claude (original C++ classes and query logic), Gemini (comparison only),
 * ChatGPT (revised setup, credential handling, queries, index, comments and result formatting),
 * instructor-provided Assignment7SQLTables.zip (schemas and data).
 * Compile: g++ Assignment7.cpp -o Assignment7.exe -lmysqlcppconn
 */
#include <mysql_driver.h> // C++ connector header for MySQL driver.
#include <mysql_connection.h> // C++ connector header for MySQL connection.
#include <cppconn/statement.h> // C++ connector header for SQL statements.
#include <cppconn/resultset.h> // C++ connector header for SQL result sets.
#include <cppconn/resultset_metadata.h> // C++ connector header for SQL result set metadata.
#include <cppconn/exception.h> // C++ connector header for SQL exceptions.

#include <algorithm> // calculate column widths for ASCII table.
#include <iostream> // read credentials and print results.
#include <memory> // manage connection and statement ownership.
#include <string> // store SQL and result values.
#include <vector> // store table definitions and result rows.
#include <utility> // ChatGPT: move table definitions instead of copying.
#include <stdexcept> // ChatGPT: report missing credentials.

/* ------------------------------------------------------------------ */
/* Connection settings for the KU account                  */
/* ------------------------------------------------------------------ */
// Source: Claude baseline; ChatGPT-assisted comments and revisions.
// Holds connection values; getters return references without copying. ChatGPT revised constructor.
class DatabaseConfig { //store KU MySQL host and default username; prompt for password.
private: // store host, user, password and schema as private members.
    std::string host_; // default KU MySQL host.
    std::string user_; // default KU MySQL username.
    std::string password_; // MySQL password entered at runtime.
    std::string schema_; // KU assigns a database with the same name as the account.

public:
    // ChatGPT revision: use the default KU username or accept another user's account.
    DatabaseConfig() : host_("tcp://mysql.eecs.ku.edu:3306"), // default KU MySQL host
                       user_("348f26_l019b757") { // default KU MySQL username
        std::string enteredUser; // Empty input keeps the default username. 
        std::cout << "MySQL username [" << user_ << "]: " << std::flush; // Prompt for username; default is KU account.
        if (!std::getline(std::cin, enteredUser)) // Read the username; empty input keeps the default.
            throw std::runtime_error("Unable to read MySQL username."); // Handle input error.
        if (!enteredUser.empty()) user_ = enteredUser; // Use the entered username if provided.
        schema_ = user_; // KU assigns a database with the same name as the account.
        std::cout << "MySQL password: " << std::flush; // Prompt for password; no echo for security.
        if (!std::getline(std::cin, password_) || password_.empty()) // Read the password; empty input is invalid.
            throw std::runtime_error("A MySQL password is required.");  // Handle missing password.
    }

    const std::string& host() const { return host_; } // Return the host without copying.
    const std::string& user() const { return user_; } // Return the username without copying.
    const std::string& password() const { return password_; } // Return the password without copying.
    const std::string& schema() const { return schema_; } // Return the schema without copying.
};

/* ------------------------------------------------------------------ */
/* Owns the MySQL connection                                           */
/* ------------------------------------------------------------------ */
// Source: Claude baseline; ChatGPT-assisted comments and revisions.
// Gets the library-owned driver, opens the connection and selects the schema. The unique pointer closes ownership automatically; createStatement returns an owned statement.
class DatabaseConnection { // Owns the MySQL connection and provides a method to create statements.
private:
    sql::mysql::MySQL_Driver* driver_;          // owned by the library
    std::unique_ptr<sql::Connection> connection_; // owned by this class

public:
    explicit DatabaseConnection(const DatabaseConfig& config) //reads the config and connects to the database
        : driver_(sql::mysql::get_mysql_driver_instance()) { // Get the library-owned driver instance.
        connection_.reset(driver_->connect(config.host(), config.user(), config.password())); // Open the connection using the provided host, username and password.
        connection_->setSchema(config.schema()); // Select the schema (database) assigned to the KU account.
    }

    // Caller receives ownership of the Statement.
    std::unique_ptr<sql::Statement> createStatement() { // Create a new statement; caller owns it.
        return std::unique_ptr<sql::Statement>(connection_->createStatement()); // Return a unique pointer to the new statement.
    }
};

/* ------------------------------------------------------------------ */
/* One table: DROP / CREATE / INSERT statements                        */
/* ------------------------------------------------------------------ */
// Source: Claude baseline; ChatGPT-assisted comments and revisions.
// Stores the table name, drop/create SQL and insert statements. Constructor initializes fields; addInsert appends SQL; getters expose read-only references.
class TableDefinition { // Represents a table definition with its SQL statements.
private:
    std::string name_; // Table name.
    std::string dropSql_; // SQL statement to drop the table if it exists.
    std::string createSql_; // SQL statement to create the table.
    std::vector<std::string> insertSql_; // SQL statements to insert records into the table.

public:
    TableDefinition(const std::string& name, const std::string& dropSql, // SQL statement to create the table.
                    const std::string& createSql) // Constructor initializes the table name, drop SQL and create SQL.
        : name_(name), dropSql_(dropSql), createSql_(createSql) {} // Initialize the table name, drop SQL and create SQL.

    void addInsert(const std::string& sql) { insertSql_.push_back(sql); } // Append an insert SQL statement to the list of insert statements.

    const std::string& name() const { return name_; } // Return the table name without copying.
    const std::string& dropSql() const { return dropSql_; } // Return the drop SQL statement without copying.
    const std::string& createSql() const { return createSql_; } // Return the create SQL statement without copying.
    const std::vector<std::string>& inserts() const { return insertSql_; } // Return the list of insert SQL statements without copying.
};

/* ------------------------------------------------------------------ */
/* Builds all five tables                                              */
/* ------------------------------------------------------------------ */
// Source: Claude baseline; ChatGPT-assisted comments and revisions.
// Stores the connection reference and table definitions. ChatGPT revised seed batches using the instructor SQL files and added an index.
class SchemaBuilder { // Builds the database schema by creating tables and inserting records.
private:
    DatabaseConnection& db_; // Reference to the database connection.
    std::vector<TableDefinition> tables; // List of table definitions to be created.

public:
    explicit SchemaBuilder(DatabaseConnection& db) : db_(db) { // Initialize the schema builder with the database connection.
        // ChatGPT revision of Claude setup: use the supplied Course schema and batch its 7 records.
        {
            TableDefinition t("Course7", // Table name is Course7.
                "Drop table if exists Course7", // SQL statement to drop the table if it exists.
                "CREATE TABLE Course7 (CourseNo CHAR(6), CrsDesc VARCHAR(50), CrsUnits INTEGER, PRIMARY KEY (CourseNo))"); // SQL statement to create the table with columns CourseNo, CrsDesc, and CrsUnits.
            // Adjacent C++ string literals form one SQL INSERT with multiple rows.
            t.addInsert("INSERT INTO Course7 (CourseNo, CrsDesc, CrsUnits) VALUES " // SQL statement to insert multiple records into the Course7 table.
                "('FIN300', 'FUNDAMENTALS OF FINANCE', 4),"
                "('FIN450', 'PRINCIPLES OF INVESTMENTS', 4),"
                "('FIN480', 'CORPORATE FINANCE', 4),"
                "('IS320', 'FUNDAMENTALS OF BUSINESS PROGRAMMING', 4),"
                "('IS460', 'SYSTEMS ANALYSIS', 4),"
                "('IS470', 'BUSINESS DATA COMMUNICATIONS', 4),"
                "('IS480', 'FUNDAMENTALS OF DATABASE MANAGEMENT', 4)");
            tables.push_back(std::move(t)); // Store the table without copying its SQL strings.
        }

        // ChatGPT revision of Claude setup: use the supplied Student schema and batch its 11 records.
        {
            TableDefinition t("Student7", // Table name is Student7.
                "Drop TABLE IF EXISTS Student7", // SQL statement to drop the table if it exists.
                "CREATE TABLE Student7 (StdNo CHAR(11), StdFirstName VARCHAR(50), StdLastName VARCHAR(50), StdCity VARCHAR(50), StdState CHAR(2), StdZip CHAR(10), StdMajor CHAR(6), StdClass CHAR(6), StdGPA DECIMAL(3,2) DEFAULT 0, PRIMARY KEY (StdNo))"); // SQL statement to create the table with columns StdNo, StdFirstName, StdLastName, StdCity, StdState, StdZip, StdMajor, StdClass, and StdGPA.
            // Adjacent C++ string literals form one SQL INSERT with multiple rows.
            t.addInsert("INSERT INTO Student7 (StdNo, StdFirstName, StdLastName, StdCity, StdState, StdMajor, StdClass, StdGPA, StdZip) VALUES "
                "('123-45-6789', 'HOMER', 'WELLS', 'SEATTLE', 'WA', 'IS', 'FR', 3.00, '98121-1111'),"
                "('124-56-7890', 'BOB', 'NORBERT', 'BOTHELL', 'WA', 'FIN', 'JR', 2.70, '98011-2121'),"
                "('234-56-7890', 'CANDY', 'KENDALL', 'TACOMA', 'WA', 'ACCT', 'JR', 3.50, '99042-3321'),"
                "('345-67-8901', 'WALLY', 'KENDALL', 'SEATTLE', 'WA', 'IS', 'SR', 2.80, '98123-1141'),"
                "('456-78-9012', 'JOE', 'ESTRADA', 'SEATTLE', 'WA', 'FIN', 'SR', 3.20, '98121-2333'),"
                "('567-89-0123', 'MARIAH', 'DODGE', 'SEATTLE', 'WA', 'IS', 'JR', 3.60, '98114-0021'),"
                "('678-90-1234', 'TESS', 'DODGE', 'REDMOND', 'WA', 'ACCT', 'SO', 3.30, '98116-2344'),"
                "('789-01-2345', 'ROBERTO', 'MORALES', 'SEATTLE', 'WA', 'FIN', 'JR', 2.50, '98121-2212'),"
                "('876-54-3210', 'CRISTOPHER', 'COLAN', 'SEATTLE', 'WA', 'IS', 'SR', 4.00, '98114-1332'),"
                "('890-12-3456', 'LUKE', 'BRAZZI', 'SEATTLE', 'WA', 'IS', 'SR', 2.20, '98116-0021'),"
                "('901-23-4567', 'WILLIAM', 'PILGRIM', 'BOTHELL', 'WA', 'IS', 'SO', 3.80, '98113-1885')");
            tables.push_back(std::move(t)); // Store the table without copying its SQL strings.
        }

        // ChatGPT revision of Claude setup: use the supplied Faculty schema and batch its 6 records.
        {
            TableDefinition t("Faculty7", // Table name is Faculty7.
                "Drop table if exists Faculty7", // SQL statement to drop the table if it exists.
                "CREATE TABLE Faculty7 (FacNo CHAR(11), FacFirstName VARCHAR(30), FacLastName VARCHAR(30), FacCity VARCHAR(30),FacState CHAR(2), FacDept CHAR(10), FacRank CHAR(4), FacSalary DECIMAL(10,2), FacSupervisor CHAR(11), FacHireDate DATE, FacZipCode CHAR(10), PRIMARY KEY (FacNo))"); // SQL statement to create the table with columns FacNo, FacFirstName, FacLastName, FacCity, FacState, FacDept, FacRank, FacSalary, FacSupervisor, FacHireDate, and FacZipCode.
            // Adjacent C++ string literals form one SQL INSERT with multiple rows.
            t.addInsert("INSERT INTO Faculty7 (FacNo, FacFirstName, FacLastName, FacCity, FacState, FacDept, FacRank, FacSalary, FacSupervisor, FacHireDate, FacZipCode) VALUES "
                "('543-21-0987', 'VICTORIA', 'EMMANUEL', 'BOTHELL', 'WA', 'MS','PROF', 120000.0, NULL, '2008-04-15', '98011-2242'),"
                "('765-43-2109', 'NICKI', 'MACON', 'BELLEVUE', 'WA', 'FIN', 'PROF', 65000.00, NULL, '2009-04-11', '98015-9945'),"
                "('654-32-1098', 'LEONARD', 'FIBON', 'SEATTLE', 'WA', 'MS', 'ASSC', 70000.00, '543-21-0987', '2006-05-01', '98121-0094'),"
                "('098-76-5432', 'LEONARD', 'VINCE', 'SEATTLE', 'WA', 'MS', 'ASST', 35000.00, '654-32-1098', '2007-04-10', '98111-9921'),"
                "('876-54-3210', 'CRISTOPHER', 'COLAN', 'SEATTLE', 'WA', 'MS', 'ASST', 40000.00, '654-32-1098', '2011-03-01', '98114-1332'),"
                "('987-65-4321', 'JULIA', 'MILLS', 'SEATTLE', 'WA', 'FIN', 'ASSC', 75000.00, '765-43-2109', '2012-03-15', '98114-9954')");
            tables.push_back(std::move(t)); // Store the table without copying its SQL strings.
        }

        // ChatGPT revision of Claude setup: use the supplied Offering schema and batch its 13 records.
        {
            TableDefinition t("Offering7", // Table name is Offering7.
                "Drop table if exists Offering7", // SQL statement to drop the table if it exists.
                "CREATE TABLE Offering7 (OfferNo INTEGER, CourseNo CHAR(6), OffTerm CHAR(6), OffYear INTEGER, OffLocation VARCHAR(30), OffTime VARCHAR(10), FacNo CHAR(11), OffDays CHAR(6) DEFAULT 'MW', PRIMARY KEY (OfferNo))"); // SQL statement to create the table with columns OfferNo, CourseNo, OffTerm, OffYear, OffLocation, OffTime, FacNo, and OffDays.
            // Adjacent C++ string literals form one SQL INSERT with multiple rows.
            t.addInsert("INSERT INTO Offering7 (OfferNo, CourseNo, OffTerm, OffYear, OffLocation, OffTime, FacNo, OffDays) VALUES "
                "(1111, 'IS320', 'SUMMER', 2020, 'BLM302', '10:30:00', NULL, 'MW'),"
                "(1234, 'IS320', 'FALL', 2019, 'BLM302', '10:30:00', '098-76-5432', 'MW'),"
                "(2222, 'IS460', 'SUMMER', 2019, 'BLM412', '13:30:00', NULL, 'TTH'),"
                "(3333, 'IS320', 'SPRING', 2020, 'BLM214', '08:30:00', '098-76-5432', 'MW'),"
                "(4321, 'IS320', 'FALL', 2019, 'BLM214', '15:30:00', '098-76-5432', 'TTH'),"
                "(4444, 'IS320', 'WINTER', 2020, 'BLM302', '15:30:00', '543-21-0987', 'TTH'),"
                "(5555, 'FIN300', 'WINTER', 2020, 'BLM207', '08:30:00', '765-43-2109', 'MW'),"
                "(5678, 'IS480', 'WINTER', 2020, 'BLM302', '10:30:00', '987-65-4321', 'MW'),"
                "(5679, 'IS480', 'SPRING', 2020, 'BLM412', '15:30:00', '876-54-3210', 'TTH'),"
                "(6666, 'FIN450', 'WINTER', 2020, 'BLM212', '10:30:00', '987-65-4321', 'TTH'),"
                "(7777, 'FIN480', 'SPRING', 2020, 'BLM305', '13:30:00', '765-43-2109', 'MW'),"
                "(8888, 'IS320', 'SUMMER', 2020, 'BLM405', '13:30:00', '654-32-1098', 'MW'),"
                "(9876, 'IS460', 'SPRING', 2020, 'BLM307', '13:30:00', '654-32-1098', 'TTH')");
            tables.push_back(std::move(t)); // Store the table without copying its SQL strings.
        }

        // ChatGPT revision of Claude setup: use the supplied Enrollment schema and batch its 38 records.
        {
            TableDefinition t("Enrollment7", // Table name is Enrollment7.
                "Drop table if exists Enrollment7", // SQL statement to drop the table if it exists.
                "CREATE TABLE Enrollment7 (OfferNo INTEGER, StdNo CHAR(11), EnrGrade DECIMAL(3,2), PRIMARY KEY (OfferNo, StdNo))"); // SQL statement to create the table with columns OfferNo, StdNo, and EnrGrade.
            // Adjacent C++ string literals form one SQL INSERT with multiple rows.
            t.addInsert("INSERT INTO Enrollment7 (OfferNO, StdNo, EnrGrade) VALUES " // SQL statement to insert multiple records into the Enrollment7 table.
                "(1234, '123-45-6789', 3.30),"
                "(1234, '234-56-7890', 3.50),"
                "(1234, '345-67-8901', 3.20),"
                "(1234, '456-78-9012', 3.10),"
                "(1234, '567-89-0123', 3.80),"
                "(1234, '678-90-1234', 3.40),"
                "(4321, '123-45-6789', 3.50),"
                "(4321, '124-56-7890', 3.20),"
                "(4321, '789-01-2345', 3.50),"
                "(4321, '876-54-3210', 3.10),"
                "(4321, '890-12-3456', 3.40),"
                "(4321, '901-23-4567', 3.10),"
                "(5555, '123-45-6789', 3.20),"
                "(5555, '124-56-7890', 2.70),"
                "(5678, '123-45-6789', 3.20),"
                "(5678, '234-56-7890', 2.80),"
                "(5678, '345-67-8901', 3.30),"
                "(5678, '456-78-9012', 3.40),"
                "(5678, '567-89-0123', 2.60),"
                "(5679, '123-45-6789', 2.00),"
                "(5679, '124-56-7890', 3.70),"
                "(5679, '678-90-1234', 3.30),"
                "(5679, '789-01-2345', 3.80),"
                "(5679, '890-12-3456', 2.90),"
                "(5679, '901-23-4567', 3.10),"
                "(6666, '234-56-7890', 3.10),"
                "(6666, '567-89-0123', 3.60),"
                "(7777, '876-54-3210', 3.40),"
                "(7777, '890-12-3456', 3.70),"
                "(7777, '901-23-4567', 3.40),"
                "(9876, '124-56-7890', 3.50),"
                "(9876, '234-56-7890', 3.20),"
                "(9876, '345-67-8901', 3.20),"
                "(9876, '456-78-9012', 3.40),"
                "(9876, '567-89-0123', 2.60),"
                "(9876, '678-90-1234', 3.30),"
                "(9876, '901-23-4567', 4.00),"
                "(1111, '901-23-4567', 0.00)");
            tables.push_back(std::move(t)); // Store the table without copying its SQL strings.
        }
    }

    void build() { // Create the tables and insert the records into the database.
        std::unique_ptr<sql::Statement> stmt = db_.createStatement(); // Create a statement to execute SQL commands.
        for (size_t i = 0; i < tables.size(); ++i) { // Loop through each table definition.
            const TableDefinition& t = tables[i]; // Get the current table definition.
            stmt->execute(t.dropSql()); // Execute the DROP TABLE statement to remove the table if it exists.
            stmt->execute(t.createSql()); // Execute the CREATE TABLE statement to create the table.
            for (size_t j = 0; j < t.inserts().size(); ++j) { // Loop through each insert statement for the current table.
                stmt->execute(t.inserts()[j]); // Execute the INSERT statement to add records to the table.
            } // Print a message indicating that the table has been created and how many insert batches were executed.
            std::cout << "Created table " << t.name() << " (" //    Print the name of the created table.
                      << t.inserts().size() << " insert batch(es))" << std::endl; //    Print the number of insert batches executed for the table.
        }
        // ChatGPT: index the enrollment lookup and grouping column for queries 2, 8 and 11.
        stmt->execute("CREATE INDEX idx_enrollment_student ON Enrollment7 (StdNo)"); // Create an index on the StdNo column of the Enrollment7 table to optimize queries that filter or group by student number.
        std::cout << std::endl; // Print a newline for better readability after creating the index.
    }
};

/* ------------------------------------------------------------------ */
/* A result set copied into memory and printed as an ASCII table       */
/* ------------------------------------------------------------------ */
// Source: Claude baseline; ChatGPT-assisted comments and revisions.
// Reads metadata, stores rows, calculates widths and prints separators and padded cells. ChatGPT combined width calculation with reading rows and moved each row into storage.
class ResultTable { // Represents a result set as an ASCII table for printing.
private: // Store the column headers, rows of data, and column widths for formatting.
    std::vector<std::string> headers_; // Column headers from the result set metadata. 
    std::vector<std::vector<std::string> > rows_; // Rows of data from the result set, each row is a vector of strings.
    std::vector<size_t> widths_; // Column widths for formatting, calculated based on the headers and data.

    void printSeparator(std::ostream& out) const { // Print a separator line based on the column widths.
        out << '+'; // Start the separator line with a '+' character.
        for (size_t c = 0; c < widths_.size(); ++c) { // Loop through each column to print the separator for that column.
            out << std::string(widths_[c] + 2, '-') << '+'; // Print a series of '-' characters based on the column width plus padding, followed by a '+' character.
        }
        out << '\n'; // End the separator line with a newline character.
    }

    void printRow(std::ostream& out, const std::vector<std::string>& row) const { // Print a row of data with proper padding based on the column widths.
        out << '|'; // Start the row with a '|' character.
        for (size_t c = 0; c < row.size(); ++c) { // Loop through each column in the row to print the data with padding.
            out << ' ' << row[c] << std::string(widths_[c] - row[c].size(), ' ') << " |"; // Print the data for the column, followed by spaces to pad it to the column width, and end with a '|' character.
        }
        out << '\n'; // End the row with a newline character.
    }

public:
    explicit ResultTable(sql::ResultSet* rs) { // Constructor that reads the result set and stores the data in memory for printing.
        sql::ResultSetMetaData* meta = rs->getMetaData(); // Get the metadata for the result set to retrieve column information.
        const unsigned int cols = meta->getColumnCount(); // Get the number of columns in the result set.

        for (unsigned int c = 1; c <= cols; ++c) { // Loop through each column to retrieve the column labels and initialize the column widths.
            headers_.push_back(meta->getColumnLabel(c)); // Store the column label.
            widths_.push_back(headers_.back().size()); // Start with the header width.
        }
        while (rs->next()) { // Loop through each row in the result set to read the data and calculate the column widths.
            std::vector<std::string> row; // Create a new row to store the data for the current row in the result set.
            for (unsigned int c = 1; c <= cols; ++c) { // Loop through each column in the current row to read the data.
                row.push_back(rs->isNull(c) ? "NULL" : std::string(rs->getString(c))); // Read the field.
                widths_[c - 1] = std::max(widths_[c - 1], row.back().size()); // Track the widest value.
            }
            rows_.push_back(std::move(row)); // Keep the row without making another copy.
        }

    }

    void print(std::ostream& out) const { // Print the result table to the specified output stream.
        printSeparator(out); // Print the top separator line.
        printRow(out, headers_); // Print the header row with column labels.
        printSeparator(out); // Print the separator line between the header and data rows.
        for (size_t r = 0; r < rows_.size(); ++r) printRow(out, rows_[r]); // Print each data row in the result set.
        printSeparator(out); // Print the bottom separator line.
        out << rows_.size() << (rows_.size() == 1 ? " row" : " rows") << "\n\n"; // Print the number of rows in the result set, handling singular and plural cases.
    }
};

/* ------------------------------------------------------------------ */
/* One numbered assignment query                                       */
/* (optional data-modifying statements run first, then the SELECT)     */
/* ------------------------------------------------------------------ */
// Source: Claude baseline; ChatGPT-assisted comments and revisions.
// Stores the query number, description, SELECT and optional modification SQL. The constructor initializes fields, addModifyingStatement appends SQL and returns the object; getters expose values.
class SqlQuery { // Represents a single SQL query with its number, description, SELECT statement, and optional modifying statements.
private:
    int number_; // Query number for identification.
    std::string description_; // Description of the query for display purposes.
    std::vector<std::string> modifyingSql_; // Optional SQL statements that modify the database before executing the SELECT statement.
    std::string selectSql_; // The SELECT SQL statement to retrieve data from the database.

public:
    SqlQuery(int number, const std::string& description, const std::string& selectSql) // Constructor initializes the query number, description, and SELECT SQL statement.
        : number_(number), description_(description), selectSql_(selectSql) {} // Initialize the query number, description, and SELECT SQL statement.

    SqlQuery& addModifyingStatement(const std::string& sql) { // Append a modifying SQL statement to the list of modifying statements and return the current object for chaining.
        modifyingSql_.push_back(sql); // Append the modifying SQL statement to the list of modifying statements.
        return *this; // Return the current object to allow method chaining.
    }

    int number() const { return number_; } // Return the query number without copying.
    const std::string& description() const { return description_; } // Return the query description without copying.
    const std::vector<std::string>& modifyingStatements() const { return modifyingSql_; } // Return the list of modifying SQL statements without copying.
    const std::string& selectSql() const { return selectSql_; } // Return the SELECT SQL statement without copying.
};

/* ------------------------------------------------------------------ */
/* Executes queries and prints the results                             */
/* ------------------------------------------------------------------ */
// Source: Claude baseline; ChatGPT-assisted comments and revisions.
// Creates a statement, prints the query heading, runs modifications, reads SELECT results and prints them. ChatGPT removed extra SQL output.
class QueryRunner { // Executes a single SQL query and prints the results to the console.
private: // Reference to the database connection used to create statements and execute queries.
    DatabaseConnection& db_; // Reference to the database connection used to create statements and execute queries.

public:
    explicit QueryRunner(DatabaseConnection& db) : db_(db) {} // Constructor initializes the query runner with the database connection.

    void run(const SqlQuery& q) { // Execute the specified SQL query and print the results to the console.
        std::unique_ptr<sql::Statement> stmt = db_.createStatement(); // Create a statement to execute SQL commands.

        std::cout << q.number() << ". " << q.description() << std::endl; // Print the query number and description to the console.
        for (size_t i = 0; i < q.modifyingStatements().size(); ++i) { // Loop through each modifying SQL statement and execute it before running the SELECT statement.
            // Execute the change before displaying the updated table.
            stmt->execute(q.modifyingStatements()[i]); // Execute the modifying SQL statement to change the database state before running the SELECT statement.
        }
        // Only the numbered description and results are required.

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery(q.selectSql())); // Execute the SELECT SQL statement and retrieve the result set.
        ResultTable table(rs.get()); // Create a ResultTable object to store the result set in memory for printing.
        table.print(std::cout); // Print the result table to the console.
    }
};

/* ------------------------------------------------------------------ */
/* The application: wires everything together                          */
/* ------------------------------------------------------------------ */
// Source: Claude baseline; ChatGPT-assisted comments and revisions.
// Owns configuration, connection and query definitions. ChatGPT revised query descriptions and SQL for queries 3, 7 and 12. run builds the schema then runs each query in order.
class Assignment7App { //  Represents the main application that wires together the database configuration, connection, and query execution.
private:
    DatabaseConfig config_; // Database configuration object that stores the host, username, password, and schema for connecting to the database.
    DatabaseConnection db_;// Database connection object that manages the connection to the MySQL database.
    std::vector<SqlQuery> queries_;//   Vector of SqlQuery objects that store the queries to be executed in the application.

    void defineQueries() { // Define the SQL queries to be executed in the application, including their descriptions and SELECT statements.
        queries_.push_back(SqlQuery(1, // Query number 1: Retrieve all student information for those whose major is 'IS' from the Student table.
            "Retrieve all student information for those whose major is 'IS' from the Student table.",
            "SELECT * FROM Student7 WHERE StdMajor = 'IS'"));//   Query 1: Retrieve all student information for those whose major is 'IS' from the Student table.

        queries_.push_back(SqlQuery(2,// Query number 2: Retrieve the student numbers of students who have enrolled in more than two courses from the Enrollment table.
            "Retrieve the student numbers (StdNo) of students who have enrolled in more than two courses from the Enrollment table.",
            "SELECT StdNo FROM Enrollment7 GROUP BY StdNo HAVING COUNT(*) > 2")); // Query 2: Retrieve the student numbers of students who have enrolled in more than two courses from the Enrollment table.

        queries_.push_back(SqlQuery(3, // Query number 3: List the first and last names of all professors from the Faculty table who have been employed for more than 15 years as of 2025, including those hired in 2010 or earlier.
            "List the first and last names of all professors from the Faculty table who have been employed for more than 15 years as of 2025, including those hired in 2010 or earlier.",
            "SELECT FacFirstName, FacLastName FROM Faculty7 "
            "WHERE FacHireDate < '2011-01-01'"));

        queries_.push_back(SqlQuery(4, // Query number 4: Retrieve all course numbers from the Offering table that were offered in Summer 2020.
            "Retrieve all course numbers from the Offering table that were offered in Summer 2020.",
            "SELECT DISTINCT CourseNo FROM Offering7 "
            "WHERE OffTerm = 'SUMMER' AND OffYear = 2020"));

        queries_.push_back(SqlQuery(5,// Query number 5: List the first and last names of all professors from the Faculty table who live in Zip code 98114.
            "List the first and last names of all professors from the Faculty table who live in Zip code 98114.",
            "SELECT FacFirstName, FacLastName FROM Faculty7 WHERE FacZipCode LIKE '98114%'"));

        queries_.push_back(SqlQuery(6, // Query number 6: Retrieve the second-highest GPA from the Student table.
            "Retrieve the second-highest GPA from the Student table.",
            "SELECT MAX(StdGPA) AS SecondHighestGPA FROM Student7 "
            "WHERE StdGPA < (SELECT MAX(StdGPA) FROM Student7)"));

        queries_.push_back(SqlQuery(7, // Query number 7: Retrieve the first and last names of individuals who appear in both the Student and Faculty tables.
            "Retrieve the first and last names of individuals who appear in both the Student and Faculty tables.",
            "SELECT DISTINCT s.StdFirstName, s.StdLastName FROM Student7 s "
            "INNER JOIN Faculty7 f ON s.StdNo = f.FacNo"));

        queries_.push_back(SqlQuery(8, // Query number 8: Retrieve the student number, first and last names, and the number of selected courses from the Student and Enrollment tables.
            "Retrieve the student number (StdNo), first and last names, and the number of selected courses from the Student and Enrollment tables.",
            "SELECT s.StdNo, s.StdFirstName, s.StdLastName, COUNT(e.OfferNo) AS NumCourses "
            "FROM Student7 s LEFT JOIN Enrollment7 e ON s.StdNo = e.StdNo "
            "GROUP BY s.StdNo, s.StdFirstName, s.StdLastName"));

        queries_.push_back(SqlQuery(9, // Query number 9: Retrieve the first and last names of professors, along with their salaries, for the top three highest-paid professors from the Faculty table.
            "Retrieve the first and last names of professors, along with their salaries, for the top three highest-paid professors from the Faculty table.",
            "SELECT FacFirstName, FacLastName, FacSalary FROM Faculty7 "
            "ORDER BY FacSalary DESC LIMIT 3"));

        queries_.push_back(SqlQuery(10, // Query number 10: Insert a junior CS student named ALICE SMITH from TOPEKA, KS, Zip 66610-1234, with student number 888-88-8888 and a GPA of 3.85 into the Student table, then display the updated table.
            "Insert a junior CS student named ALICE SMITH from TOPEKA, KS, Zip 66610-1234, with student number 888-88-8888 and a GPA of 3.85 into the Student table. Then display the updated table using SELECT * FROM Student.",
            "SELECT * FROM Student7")
            .addModifyingStatement(// Insert the new student record into the Student7 table.
                "INSERT INTO Student7 (StdNo, StdFirstName, StdLastName, StdCity, StdState, "
                "StdZip, StdMajor, StdClass, StdGPA) VALUES ('888-88-8888', 'ALICE', 'SMITH', "
                "'TOPEKA', 'KS', '66610-1234', 'CS', 'JR', 3.85)"));

        queries_.push_back(SqlQuery(11,// Query number 11: Retrieve all student information from the Student table for students who do not have any enrollment records in the Enrollment table.
            "Retrieve all student information from the Student table for students who do not have any enrollment records in the Enrollment table.",
            "SELECT * FROM Student7 s WHERE NOT EXISTS "
            "(SELECT 1 FROM Enrollment7 e WHERE e.StdNo = s.StdNo)"));

        // NOTE: the assignment gives no new Zip code for Bob; 66204 (Overland Park) is used.
        queries_.push_back(SqlQuery(12,// Query number 12: Update the city and zip code for student BOB NORBERT in the Student table to reflect his move to Overland Park, Kansas (KS), and then display the updated table.
            "Student BOB NORBERT has moved to Overland Park, Kansas (KS). Update the StdCity and StdZip fields in the Student table to reflect this change, and then display the updated table using SELECT * FROM Student.",
            "SELECT * FROM Student7")
            .addModifyingStatement(// Update the StdCity, StdState, and StdZip fields for student BOB NORBERT in the Student7 table to reflect his move to Overland Park, Kansas (KS).
                "UPDATE Student7 SET StdCity = 'OVERLAND PARK', StdState = 'KS', "
                "StdZip = '66204' WHERE StdNo = '124-56-7890'"));
    }

public:
    Assignment7App() : config_(), db_(config_) { defineQueries(); }// Constructor initializes the database configuration, connection, and defines the SQL queries to be executed.

    void run() { // Execute the application by building the schema and running the defined queries.
        SchemaBuilder schema(db_); // Create a SchemaBuilder object to build the database schema using the database connection.
        schema.build(); // Build the database schema by creating tables and inserting records.

        QueryRunner runner(db_); // Create a QueryRunner object to execute the defined SQL queries using the database connection.
        for (size_t i = 0; i < queries_.size(); ++i) { // Loop through each defined SQL query and execute it using the QueryRunner.
            runner.run(queries_[i]); // Execute the current SQL query and print the results to the console.
        }
    }
};

// Source: Claude. Start the app; report SQL or other errors and return a failure code.
int main() { // Main function to start the application and handle exceptions.
    try {// Start the application and handle any exceptions that may occur during execution.
        Assignment7App app;// Create an instance of the Assignment7App class to initialize the application.
        app.run();// Run the application, which builds the schema and executes the defined SQL queries.
    } catch (sql::SQLException& e) { // Catch any SQL exceptions that may occur during database operations.
        std::cerr << "MySQL error " << e.getErrorCode() << " (SQLState " << e.getSQLState() // Print the MySQL error code and SQL state for debugging purposes.
                  << "): " << e.what() << std::endl;// Print the error message associated with the SQL exception.
        return 1;// Return a failure code to indicate that an error occurred during execution.
    } catch (std::exception& e) {// Catch any other standard exceptions that may occur during execution.
        std::cerr << "Error: " << e.what() << std::endl;// Print the error message associated with the standard exception.
        return 1;// Return a failure code to indicate that an error occurred during execution.
    }
    return 0;// Return a success code to indicate that the application executed successfully without any errors.
}
