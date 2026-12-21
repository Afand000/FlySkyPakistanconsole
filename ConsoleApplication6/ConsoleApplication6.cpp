#include <iostream>
#include <fstream>
#include <sstream>
#include <string>    //to use string cmds
#include <vector>
#include <algorithm>
#include <iomanip>
#include <stdexcept>
#include <cctype>
using namespace std; //added namespace std

const int TOTAL_SEATS = 110;   // seats per flight
const int BUSINESS_LAST = 25;  // seats 1-25 business, 26-110 economy
const int CURRENT_YEAR = 2026; // used for passport-expiry validation


// =====================================================================
//  EXCEPTIONS
// =====================================================================
class ReservationException : public runtime_error {
public:
    explicit ReservationException(const string& msg) : runtime_error(msg) {}
};
class InvalidInputException : public ReservationException {
public:
    explicit InvalidInputException(const string& msg) : ReservationException(msg) {}
};
class SeatException : public ReservationException {
public:
    explicit SeatException(const string& msg) : ReservationException(msg) {}
};
class NotFoundException : public ReservationException {
public:
    explicit NotFoundException(const string& msg) : ReservationException(msg) {}
};
class FileException : public ReservationException {
public:
    explicit FileException(const string& msg) : ReservationException(msg) {}
};
struct EndOfInput {};   // thrown when stdin is closed (Ctrl+Z )

// =====================================================================
//  HELPER FUNCTIONS (input + validation)
// =====================================================================
string trim(const string& s) {               //removed extra spaces from beginning and end
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

string toUpper(string s) {
    for (size_t i = 0; i < s.size(); i++) s[i] = (char)toupper((unsigned char)s[i]);
    return s;
}

string toLower(string s) {
    for (size_t i = 0; i < s.size(); i++) s[i] = (char)tolower((unsigned char)s[i]);
    return s;
}

vector<string> split(const string& line, char delim) {
    vector<string> parts;
    string item;
    stringstream ss(line);
    while (getline(ss, item, delim)) parts.push_back(item);
    return parts;
}

string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) throw EndOfInput();
    return trim(s);
}

int parseInt(const string& s) {        //converts a string into an integer
    size_t pos = 0;
    int value = 0;
    try {
        value = stoi(s, &pos);
    }
    catch (const exception&) {
        throw InvalidInputException("Please enter a whole number.");
    }
    if (pos != s.size()) throw InvalidInputException("Please enter a whole number.");
    return value;
}

int readInt(const string& prompt, int lo, int hi) {        //keeps asking the user for input until he gives the correct input
    while (true) {
        try {
            int v = parseInt(readLine(prompt));
            if (v < lo || v > hi)
                throw InvalidInputException("Value must be between " + to_string(lo) +
                    " and " + to_string(hi) + ".");
            return v;
        }
        catch (const InvalidInputException& e) {
            cout << "  [!] " << e.what() << "\n";
        }
    }
}

string readText(const string& prompt, const string& field) {      //prevents user from entering empty space
    while (true) {
        try {
            string s = readLine(prompt);
            if (s.empty()) throw InvalidInputException(field + " cannot be empty.");
            if (s.find('|') != string::npos)
                throw InvalidInputException(field + " must not contain the '|' character.");
            return s;
        }
        catch (const InvalidInputException& e) {
            cout << "  [!] " << e.what() << "\n";
        }
    }
}


string normalizeCNIC(const string& raw) {          // Accepts 13 digits and returns XXXXX-XXXXXXX-X form
    string digits;
    for (size_t i = 0; i < raw.size(); i++) {
        if (isdigit((unsigned char)raw[i])) digits += raw[i];
        else if (raw[i] != '-') throw InvalidInputException("CNIC may contain only digits and dashes.");
    }
    if (digits.size() != 13) throw InvalidInputException("CNIC must contain exactly 13 digits.");
    return digits.substr(0, 5) + "-" + digits.substr(5, 7) + "-" + digits.substr(12, 1);
}

string readCNIC(const string& prompt) {           //keeps asking user for cnic till they give a correct one
    while (true) {
        try {
            return normalizeCNIC(readLine(prompt));
        }
        catch (const InvalidInputException& e) {
            cout << "  [!] " << e.what() << "\n";
        }
    }
}

// =====================================================================
//  SEAT
// =====================================================================
class Seat {
    int  seatNumber;
    bool isBooked;
    bool isCrewReserved;
public:
    Seat(int num = 0, bool booked = false, bool reserved = false)
        : seatNumber(num), isBooked(booked), isCrewReserved(reserved) {
    }
    int  getSeatNumber()     const { return seatNumber; }
    bool getIsBooked()       const { return isBooked; }
    bool getIsCrewReserved() const { return isCrewReserved; }
    bool isAvailable()       const { return !isBooked && !isCrewReserved; }
    bool isWindow()          const { return seatNumber % 6 == 0; }
    void book() { isBooked = true; }
    void unbook() { isBooked = false; }
};

// =====================================================================
//  FLIGHT (abstract base) + AIRLINES  (single inheritance, overriding)
// =====================================================================
class Flight {        //stores all the flight details
protected:
    string name, origin, destination;
    int    type;                       // 1 = domestic, 2 = international
    string flightNumber, departureTime, departureDay;
    vector<Seat> seats;                // STL container of Seat objects
public:
    Flight(string n, string o, string d, int t,
        string fNum, string time, string day)
        : name(n), origin(o), destination(d), type(t),
        flightNumber(fNum), departureTime(time), departureDay(day)
    {
        resetSeats();
    }
    virtual ~Flight() {}

    string getName()          const { return name; }
    string getOrigin()        const { return origin; }
    string getDestination()   const { return destination; }
    int    getType()          const { return type; }
    string getFlightNumber()  const { return flightNumber; }
    string getDepartureTime() const { return departureTime; }
    string getDepartureDay()  const { return departureDay; }

    void resetSeats() {
        seats.clear();
        for (int i = 0; i < TOTAL_SEATS; i++) {
            bool crew = (i == 33 || i == 36 || i == 76);   // seats 34, 37, 77
            seats.push_back(Seat(i + 1, false, crew));
        }
    }

    static bool seatInClass(int seat, int classType) {
        return (classType == 1) ? (seat <= BUSINESS_LAST) : (seat > BUSINESS_LAST);
    }

    int getAvailableSeats() const {
        return (int)count_if(seats.begin(), seats.end(),
            [](const Seat& s) { return s.isAvailable(); });
    }

    vector<int> getAvailableSeatNumbers(int classType) const {
        vector<int> result;
        for (size_t i = 0; i < seats.size(); i++)
            if (seats[i].isAvailable() && seatInClass(seats[i].getSeatNumber(), classType))
                result.push_back(seats[i].getSeatNumber());
        return result;
    }

    // Throws SeatException if the seat cannot be booked in this class.
    void validateSeat(int seat, int classType) const {
        if (seat < 1 || seat > TOTAL_SEATS)
            throw SeatException("Seat number must be between 1 and " + to_string(TOTAL_SEATS) + ".");
        if (!seatInClass(seat, classType))
            throw SeatException("Seat " + to_string(seat) + " is not in " +
                string(classType == 1 ? "Business" : "Economy") + " class.");
        const Seat& s = seats[seat - 1];
        if (s.getIsCrewReserved())
            throw SeatException("Seat " + to_string(seat) + " is reserved for crew.");
        if (s.getIsBooked())
            throw SeatException("Seat " + to_string(seat) + " is already booked.");
    }

    void bookSeat(int seat) { validateSeat(seat, seat <= BUSINESS_LAST ? 1 : 2); seats[seat - 1].book(); }
    void releaseSeat(int seat) {
        if (seat < 1 || seat > TOTAL_SEATS) throw SeatException("Invalid seat number.");
        seats[seat - 1].unbook();
    }

    virtual double getMultiplier() const = 0;            // pure virtual
    virtual string getFlightInfo() const {               // overridden below
        return flightNumber + " | " + name + " | " + origin + " -> " + destination
            + " | " + departureDay + " " + departureTime;
    }
    // used by the template displayRecords<T>()
    string summary() const {
        return getFlightInfo() + " | " + to_string(getAvailableSeats()) + " seats";
    }
};

class PIA : public Flight {
public:
    PIA(string o, string d, int t, string fNum, string time, string day)
        : Flight("PIA", o, d, t, fNum, time, day) {
    }
    double getMultiplier() const override { return 1.0; }
    string getFlightInfo() const override { return Flight::getFlightInfo() + " [National Carrier]"; }
};

class SereneAir : public Flight {
public:
    SereneAir(string o, string d, int t, string fNum, string time, string day)
        : Flight("Serene Air", o, d, t, fNum, time, day) {
    }
    double getMultiplier() const override { return 1.1; }
    string getFlightInfo() const override { return Flight::getFlightInfo() + " [Premium Service]"; }
};

class AirBlue : public Flight {
public:
    AirBlue(string o, string d, int t, string fNum, string time, string day)
        : Flight("AirBlue", o, d, t, fNum, time, day) {
    }
    double getMultiplier() const override { return 0.9; }
    string getFlightInfo() const override { return Flight::getFlightInfo() + " [Value Fares]"; }
};

class AirSial : public Flight {
public:
    AirSial(string o, string d, int t, string fNum, string time, string day)
        : Flight("AirSial", o, d, t, fNum, time, day) {
    }
    double getMultiplier() const override { return 1.2; }
    string getFlightInfo() const override { return Flight::getFlightInfo() + " [Regional Network]"; }
};

// Creates the right Flight subclass from an airline name (used when loading flights.txt)
Flight* makeFlight(const string& airline, const string& o, const string& d, int t,
    const string& fNum, const string& time, const string& day)
{
    if (airline == "PIA")        return new PIA(o, d, t, fNum, time, day);
    if (airline == "Serene Air") return new SereneAir(o, d, t, fNum, time, day);
    if (airline == "AirBlue")    return new AirBlue(o, d, t, fNum, time, day);
    if (airline == "AirSial")    return new AirSial(o, d, t, fNum, time, day);
    throw FileException("Unknown airline in flights.txt: " + airline);
}

// =====================================================================
//  TRAVEL DOCUMENT (second base class for multiple inheritance)
// =====================================================================
class TravelDocument {
protected:
    string passportNumber;
    int    passportExpiryYear;
public:
    TravelDocument(string pn = "", int exp = 0) : passportNumber(pn), passportExpiryYear(exp) {}
    virtual ~TravelDocument() {}

    string getPassportNumber() const { return passportNumber; }
    int    getPassportExpiryYear() const { return passportExpiryYear; }

    // 7-9 letters/digits
    static bool isValidNumber(const string& pn) {
        if (pn.size() < 7 || pn.size() > 9) return false;
        for (size_t i = 0; i < pn.size(); i++)
            if (!isalnum((unsigned char)pn[i])) return false;
        return true;
    }
    bool isDocumentValid() const {                    // the "document-check function"
        return isValidNumber(passportNumber) && passportExpiryYear >= CURRENT_YEAR;
    }
};

// =====================================================================
//  PASSENGER (abstract base) + subclasses
// =====================================================================
class Passenger {
protected:
    string name, address, nationality, cnic;
    int    age, baggageWeight;
public:
    Passenger(string n = "", string a = "", string nat = "",
        string c = "", int ag = 0, int bag = 0)
        : name(n), address(a), nationality(nat), cnic(c), age(ag), baggageWeight(bag) {
    }
    virtual ~Passenger() {}

    string getName()          const { return name; }
    string getAddress()       const { return address; }
    string getNationality()   const { return nationality; }
    string getCNIC()          const { return cnic; }
    int    getAge()           const { return age; }
    int    getBaggageWeight() const { return baggageWeight; }

    virtual int    calculateFare(int seatNumber)  const = 0;
    virtual int    getFreeBaggage(int classType)  const = 0;
    virtual int    getBaggageCharge()             const = 0;   // Rs per extra kg
    virtual string getCategory()                  const = 0;
    virtual string getExtraInfo()                 const { return ""; }
};

class DomesticPassenger : public Passenger {
public:
    DomesticPassenger(string n = "", string a = "", string nat = "",
        string c = "", int ag = 0, int bag = 0)
        : Passenger(n, a, nat, c, ag, bag) {
    }
    int calculateFare(int seatNumber) const override {
        int fare = (seatNumber <= BUSINESS_LAST) ? 20000 : 15000;
        if (age < 12) fare = (int)(fare * 0.7);          // child discount
        if (seatNumber % 6 == 0) fare += 2000;           // window-seat charge
        return fare;
    }
    int    getFreeBaggage(int classType) const override { return (classType == 1) ? 30 : 20; }
    int    getBaggageCharge()            const override { return 1000; }
    string getCategory()                 const override { return "Domestic"; }
};

// Multiple inheritance: an international passenger IS a passenger
// and HAS travel-document data.
class InternationalPassenger : public Passenger, public TravelDocument {
public:
    InternationalPassenger(string n = "", string a = "", string nat = "",
        string c = "", int ag = 0, int bag = 0,
        string passport = "", int expiry = 0)
        : Passenger(n, a, nat, c, ag, bag), TravelDocument(passport, expiry) {
    }
    int calculateFare(int seatNumber) const override {
        int fare = (seatNumber <= BUSINESS_LAST) ? 90000 : 70000;
        if (age < 12) fare = (int)(fare * 0.7);
        if (seatNumber % 6 == 0) fare += 2000;
        return fare;
    }
    int    getFreeBaggage(int classType) const override { return (classType == 1) ? 40 : 30; }
    int    getBaggageCharge()            const override { return 2000; }
    string getCategory()                 const override { return "International"; }
    string getExtraInfo() const override {
        return "Passport " + passportNumber + " (exp. " + to_string(passportExpiryYear) + ")";
    }
};

Passenger* buildPassenger(int flightType, const string& nm, const string& addr,
    const string& nat, const string& cnic, int age, int bag,
    const string& passport, int expiry)
{
    if (flightType == 1) return new DomesticPassenger(nm, addr, nat, cnic, age, bag);
    return new InternationalPassenger(nm, addr, nat, cnic, age, bag, passport, expiry);
}

// =====================================================================
//  BOOKING
// =====================================================================
class Booking {
    static int totalBookings;          // static member shared by all bookings

    Seat       seat;
    Passenger* passenger;              // owned by the Booking
    int        fare;
    int        baggageFare;
    Flight* flight;                    // not owned (association)
    int        classType;
    string     bookingID;

    friend void printReceipt(const Booking& b);   // justified friend (see below)
public:
    Booking(const Seat& s, Passenger* p, int f, int bf,
        Flight* fl, int ct, const string& bid)
        : seat(s), passenger(p), fare(f), baggageFare(bf),
        flight(fl), classType(ct), bookingID(bid)
    {
        totalBookings++;
    }
    ~Booking() {
        delete passenger;              // release the passenger we own
        totalBookings--;
    }
    Booking(const Booking&) = delete;              // a booking owns its passenger,
    Booking& operator=(const Booking&) = delete;   // so copying is not allowed

    static int getTotalBookings() { return totalBookings; }

    int        getFare()          const { return fare; }
    int        getBaggageFare()   const { return baggageFare; }
    int        getTotalFare()     const { return fare + baggageFare; }
    int        getSeatNumber()    const { return seat.getSeatNumber(); }
    int        getClassType()     const { return classType; }
    string     getBookingID()     const { return bookingID; }
    Passenger* getPassenger()     const { return passenger; }
    Flight* getFlight()           const { return flight; }

    // Two bookings are the same booking if their IDs are equal.
    bool operator==(const Booking& other) const { return bookingID == other.bookingID; }
    bool operator!=(const Booking& other) const { return !(*this == other); }

    string summary() const {
        return bookingID + " | " + passenger->getName() + " | " + passenger->getCNIC()
            + " | " + flight->getFlightNumber() + " | Seat " + to_string(seat.getSeatNumber())
            + " | Rs. " + to_string(getTotalFare());
    }
};
int Booking::totalBookings = 0;

// ---- Friend function: prints the e-ticket/receipt ------------------
// It is a friend because a receipt needs the private fare split, seat and
// class of a booking, and we do not want to expose extra public setters or
// getters just for printing.
static void ticketBorder() { cout << "+" << string(48, '-') << "+\n"; }
static void ticketHeading(const string& t) { cout << "|  " << left << setw(45) << t << " |\n"; }
static void ticketRow(const string& label, const string& value) {
    cout << "|  " << left << setw(14) << label << setw(31) << value << " |\n";
}

void printReceipt(const Booking& b) {
    const Passenger* p = b.passenger;
    const Flight* fl = b.flight;
    int freeBag = p->getFreeBaggage(b.classType);

    cout << "\n";
    ticketBorder();
    ticketHeading("      E-TICKET - FLY SKY PAKISTAN");
    ticketBorder();
    ticketRow("Booking ID:", b.bookingID);
    ticketBorder();
    ticketHeading("PASSENGER DETAILS");
    ticketRow("Name:", p->getName());
    ticketRow("CNIC:", p->getCNIC());
    ticketRow("Age:", to_string(p->getAge()) + " years");
    ticketRow("Nationality:", p->getNationality());
    ticketRow("Category:", p->getCategory());
    if (!p->getExtraInfo().empty()) ticketRow("Document:", p->getExtraInfo());
    ticketBorder();
    ticketHeading("FLIGHT DETAILS");
    ticketRow("Flight:", fl->getFlightNumber());
    ticketRow("Airline:", fl->getName());
    ticketRow("Route:", fl->getOrigin() + " -> " + fl->getDestination());
    ticketRow("Departure:", fl->getDepartureDay() + " " + fl->getDepartureTime());
    ticketBorder();
    ticketHeading("SEAT DETAILS");
    ticketRow("Seat:", to_string(b.seat.getSeatNumber()) + (b.seat.isWindow() ? " (Window)" : ""));
    ticketRow("Class:", b.classType == 1 ? "Business Class" : "Economy Class");
    ticketBorder();
    ticketHeading("BAGGAGE DETAILS");
    ticketRow("Weight:", to_string(p->getBaggageWeight()) + " kg");
    ticketRow("Free allowance:", to_string(freeBag) + " kg");
    if (p->getBaggageWeight() > freeBag)
        ticketRow("Excess:", to_string(p->getBaggageWeight() - freeBag) + " kg");
    ticketBorder();
    ticketHeading("FARE BREAKDOWN");
    ticketRow("Base fare:", "Rs. " + to_string(b.fare));
    if (b.baggageFare > 0) ticketRow("Baggage:", "Rs. " + to_string(b.baggageFare));
    ticketRow("TOTAL:", "Rs. " + to_string(b.fare + b.baggageFare));
    ticketBorder();
    cout << "Have a pleasant journey with " << fl->getName() << "!\n";
}

// ---- Function template: prints any list of records that has summary() ----
template <typename T>
void displayRecords(const vector<T*>& records, const string& title) {
    cout << "\n+" << string(78, '=') << "+\n";
    cout << "| " << left << setw(77) << title << "|\n";
    cout << "+" << string(78, '=') << "+\n";
    int n = 1;
    for (size_t i = 0; i < records.size(); i++)
        cout << right << setw(3) << n++ << ". " << records[i]->summary() << "\n";
    cout << left;
}

// =====================================================================
//  RESERVATION SYSTEM
// =====================================================================
class ReservationSystem {
    vector<Flight*>  flights;
    vector<Booking*> bookings;
    int totalRevenue, bookingIDCounter;

    void clearBookings();
    void restoreBooking(const string& line);
    Flight* parseFlight(const string& line, int lineNo) const;
public:
    ReservationSystem();
    ~ReservationSystem();
    ReservationSystem(const ReservationSystem&) = delete;
    ReservationSystem& operator=(const ReservationSystem&) = delete;

    void initializeFlights();
    int  getTotalRevenue() const { return totalRevenue; }
    const vector<Booking*>& getBookings() const { return bookings; }

    vector<Flight*> getFlightsByType(int flightType) const;
    Flight* getFlightByNumber(const string& fNum) const;

    Booking* createBooking(Flight* f, int classType,
        const string& nm, const string& addr, const string& nat,
        const string& cnic, int age, int bagWeight, int seatNo,
        const string& passport = "", int passportExpiry = 0);
    void removeBooking(Booking* b);                        // rollback (no refund)
    void applyGroupDiscount(int count, int& totalFare);

    // Overloaded search functions
    Booking* findBooking(const string& bookingID) const;
    Booking* findBooking(int seatNumber, const string& flightNum = "") const;
    vector<Booking*> findByCNIC(const string& cnic) const;
    vector<Booking*> findByName(const string& nm) const;

    void cancelBooking(const string& bookingID, int& origFare, int& charge, int& refund);
    vector<Booking*> sortedBookings(int mode) const;

    void saveToFile() const;
    bool loadFromFile(int& skippedRecords);
};

ReservationSystem::ReservationSystem() : totalRevenue(0), bookingIDCounter(1000) {
    initializeFlights();
}

ReservationSystem::~ReservationSystem() {
    for (size_t i = 0; i < bookings.size(); i++) delete bookings[i];
    for (size_t i = 0; i < flights.size(); i++) delete flights[i];
}

void ReservationSystem::initializeFlights() {
    flights.push_back(new PIA("Islamabad", "Karachi", 1, "PK-300", "08:00 AM", "Monday"));
    flights.push_back(new SereneAir("Lahore", "Karachi", 1, "ER-501", "10:30 AM", "Monday"));
    flights.push_back(new AirBlue("Islamabad", "Lahore", 1, "PA-200", "02:00 PM", "Monday"));
    flights.push_back(new PIA("Karachi", "Peshawar", 1, "PK-350", "06:00 PM", "Tuesday"));
    flights.push_back(new AirSial("Multan", "Quetta", 1, "PF-100", "09:00 AM", "Tuesday"));
    flights.push_back(new PIA("Pakistan", "Saudi Arabia", 2, "PK-700", "11:00 PM", "Monday"));
    flights.push_back(new SereneAir("Pakistan", "UAE", 2, "ER-800", "01:00 AM", "Tuesday"));
    flights.push_back(new AirBlue("Pakistan", "Turkey", 2, "PA-900", "03:00 AM", "Wednesday"));
    flights.push_back(new PIA("Pakistan", "Qatar", 2, "PK-750", "05:00 PM", "Wednesday"));
    flights.push_back(new AirSial("Pakistan", "Malaysia", 2, "PF-600", "11:30 PM", "Thursday"));
}

vector<Flight*> ReservationSystem::getFlightsByType(int flightType) const {
    vector<Flight*> result;
    for (size_t i = 0; i < flights.size(); i++)
        if (flights[i]->getType() == flightType && flights[i]->getAvailableSeats() > 0)
            result.push_back(flights[i]);
    return result;
}

Flight* ReservationSystem::getFlightByNumber(const string& fNum) const {
    vector<Flight*>::const_iterator it = find_if(flights.begin(), flights.end(),
        [&](Flight* f) { return f->getFlightNumber() == fNum; });
    return (it == flights.end()) ? nullptr : *it;
}

Booking* ReservationSystem::createBooking(Flight* f, int classType,
    const string& nm, const string& addr, const string& nat,
    const string& cnic, int age, int bagWeight, int seatNo,
    const string& passport, int passportExpiry)
{
    if (!f) throw NotFoundException("Flight not found.");
    f->validateSeat(seatNo, classType);

    if (f->getType() == 2) {
        TravelDocument doc(passport, passportExpiry);
        if (!doc.isDocumentValid())
            throw InvalidInputException("Invalid or expired passport for an international flight.");
    }

    Passenger* p = buildPassenger(f->getType(), nm, addr, nat, cnic, age, bagWeight,
        passport, passportExpiry);

    // runtime polymorphism: the right fare rule is chosen by the passenger's real type
    int baseFare = p->calculateFare(seatNo);
    int fare = (int)(baseFare * f->getMultiplier());
    int freeBag = p->getFreeBaggage(classType);
    int baggageFare = (bagWeight > freeBag) ? (bagWeight - freeBag) * p->getBaggageCharge() : 0;

    f->bookSeat(seatNo);
    string bid = "FSP" + to_string(bookingIDCounter++);
    Booking* b = new Booking(Seat(seatNo, true, false), p, fare, baggageFare, f, classType, bid);
    bookings.push_back(b);
    totalRevenue += b->getTotalFare();
    return b;
}

void ReservationSystem::removeBooking(Booking* b) {
    vector<Booking*>::iterator it = find(bookings.begin(), bookings.end(), b);
    if (it == bookings.end()) return;
    b->getFlight()->releaseSeat(b->getSeatNumber());
    totalRevenue -= b->getTotalFare();
    delete b;
    bookings.erase(it);
}

void ReservationSystem::applyGroupDiscount(int count, int& totalFare) {
    if (count >= 5) {
        int discount = (int)(totalFare * 0.05);
        totalFare -= discount;
        totalRevenue -= discount;
    }
}

// ---- overloaded search ----------------------------------------------
Booking* ReservationSystem::findBooking(const string& bookingID) const {
    string id = toUpper(bookingID);
    vector<Booking*>::const_iterator it = find_if(bookings.begin(), bookings.end(),
        [&](Booking* b) { return b->getBookingID() == id; });
    return (it == bookings.end()) ? nullptr : *it;
}

// flightNum is optional: seat numbers repeat on every flight, so an empty
// flightNum returns the first booking that has this seat number.
Booking* ReservationSystem::findBooking(int seatNumber, const string& flightNum) const {
    string fn = toUpper(flightNum);
    vector<Booking*>::const_iterator it = find_if(bookings.begin(), bookings.end(),
        [&](Booking* b) {
            return b->getSeatNumber() == seatNumber &&
                (fn.empty() || b->getFlight()->getFlightNumber() == fn);
        });
    return (it == bookings.end()) ? nullptr : *it;
}

vector<Booking*> ReservationSystem::findByCNIC(const string& cnic) const {
    vector<Booking*> result;
    copy_if(bookings.begin(), bookings.end(), back_inserter(result),
        [&](Booking* b) { return b->getPassenger()->getCNIC() == cnic; });
    return result;
}

vector<Booking*> ReservationSystem::findByName(const string& nm) const {
    vector<Booking*> result;
    string key = toLower(nm);
    copy_if(bookings.begin(), bookings.end(), back_inserter(result),
        [&](Booking* b) { return toLower(b->getPassenger()->getName()) == key; });
    return result;
}

void ReservationSystem::cancelBooking(const string& bookingID,
    int& origFare, int& charge, int& refund)
{
    Booking* b = findBooking(bookingID);
    if (!b) throw NotFoundException("No booking found with ID " + bookingID + ".");
    origFare = b->getTotalFare();
    charge = (int)(origFare * 0.10);          // 10% cancellation charge
    refund = origFare - charge;
    removeBooking(b);                          // frees seat, deletes booking
    totalRevenue += (origFare - refund);       // removeBooking took the full fare out;
}                                              // the retained charge stays as revenue

vector<Booking*> ReservationSystem::sortedBookings(int mode) const {
    vector<Booking*> v(bookings);
    if (mode == 2)
        sort(v.begin(), v.end(), [](Booking* a, Booking* b) { return a->getTotalFare() > b->getTotalFare(); });
    else if (mode == 3)
        sort(v.begin(), v.end(), [](Booking* a, Booking* b) {
        return toLower(a->getPassenger()->getName()) < toLower(b->getPassenger()->getName()); });
    else if (mode == 4)
        sort(v.begin(), v.end(), [](Booking* a, Booking* b) { return a->getBookingID() < b->getBookingID(); });
    return v;                                  // mode 1: booking order
}

// =====================================================================
//  FILE HANDLING
//   flights.txt  : airline|origin|destination|type|flightNo|time|day
//   bookings.txt : line 1  -> nextBookingCounter|totalRevenue
//                  line 2+ -> id|flightNo|seat|class|name|address|nationality|
//                             cnic|age|baggage|fare|baggageFare|passport|expiry
//  Seat availability is rebuilt from the bookings, so it can never disagree.
// =====================================================================
void ReservationSystem::saveToFile() const {
    ofstream ff("flights.txt");
    if (!ff.is_open()) throw FileException("Cannot open flights.txt for writing.");
    for (size_t i = 0; i < flights.size(); i++) {
        const Flight* f = flights[i];
        ff << f->getName() << "|" << f->getOrigin() << "|" << f->getDestination() << "|"
            << f->getType() << "|" << f->getFlightNumber() << "|"
            << f->getDepartureTime() << "|" << f->getDepartureDay() << "\n";
    }
    ff.close();
    if (ff.fail()) throw FileException("Error while writing flights.txt.");

    ofstream bf("bookings.txt");
    if (!bf.is_open()) throw FileException("Cannot open bookings.txt for writing.");
    bf << bookingIDCounter << "|" << totalRevenue << "\n";
    for (size_t i = 0; i < bookings.size(); i++) {
        const Booking* b = bookings[i];
        const Passenger* p = b->getPassenger();
        const TravelDocument* doc = dynamic_cast<const TravelDocument*>(p);   // only international
        bf << b->getBookingID() << "|" << b->getFlight()->getFlightNumber() << "|"
            << b->getSeatNumber() << "|" << b->getClassType() << "|"
            << p->getName() << "|" << p->getAddress() << "|" << p->getNationality() << "|"
            << p->getCNIC() << "|" << p->getAge() << "|" << p->getBaggageWeight() << "|"
            << b->getFare() << "|" << b->getBaggageFare() << "|"
            << (doc ? doc->getPassportNumber() : string("-")) << "|"
            << (doc ? doc->getPassportExpiryYear() : 0) << "\n";
    }
    bf.close();
    if (bf.fail()) throw FileException("Error while writing bookings.txt.");
}

Flight* ReservationSystem::parseFlight(const string& line, int lineNo) const {
    vector<string> f = split(line, '|');
    if (f.size() != 7)
        throw FileException("flights.txt line " + to_string(lineNo) + " is not valid.");
    try {
        return makeFlight(f[0], f[1], f[2], parseInt(f[3]), f[4], f[5], f[6]);
    }
    catch (const InvalidInputException&) {
        throw FileException("flights.txt line " + to_string(lineNo) + " has a bad flight type.");
    }
}

void ReservationSystem::clearBookings() {
    for (size_t i = 0; i < bookings.size(); i++) delete bookings[i];
    bookings.clear();
    for (size_t i = 0; i < flights.size(); i++) flights[i]->resetSeats();
    totalRevenue = 0;
    bookingIDCounter = 1000;
}

void ReservationSystem::restoreBooking(const string& line) {
    vector<string> f = split(line, '|');
    if (f.size() != 14) throw FileException("Booking record has the wrong number of fields.");

    Flight* fl = getFlightByNumber(f[1]);
    if (!fl) throw NotFoundException("Booking refers to unknown flight " + f[1] + ".");

    int seatNo = parseInt(f[2]);
    int classType = parseInt(f[3]);
    int age = parseInt(f[8]);
    int bag = parseInt(f[9]);
    int fare = parseInt(f[10]);
    int baggageFare = parseInt(f[11]);
    int expiry = parseInt(f[13]);
    if (classType != 1 && classType != 2) throw FileException("Bad class type in booking record.");

    fl->validateSeat(seatNo, classType);       // throws SeatException if taken/invalid

    Passenger* p = buildPassenger(fl->getType(), f[4], f[5], f[6], f[7], age, bag, f[12], expiry);
    Booking* b = new Booking(Seat(seatNo, true, false), p, fare, baggageFare, fl, classType, f[0]);

    // operator== : skip a record whose booking ID already exists
    bool duplicate = any_of(bookings.begin(), bookings.end(),
        [&](Booking* x) { return *x == *b; });
    if (duplicate) {
        delete b;
        throw ReservationException("Duplicate booking ID " + f[0] + ".");
    }
    fl->bookSeat(seatNo);
    bookings.push_back(b);
}

// Returns true if saved bookings were found. Records that cannot be restored
// are skipped and counted in skippedRecords instead of stopping the program.
bool ReservationSystem::loadFromFile(int& skippedRecords) {
    skippedRecords = 0;

    // 1. read flights.txt into a temporary list (nothing is changed yet)
    vector<Flight*> loaded;
    ifstream ff("flights.txt");
    if (ff.is_open()) {
        try {
            string line;
            int lineNo = 0;
            while (getline(ff, line)) {
                lineNo++;
                line = trim(line);
                if (!line.empty()) loaded.push_back(parseFlight(line, lineNo));
            }
            if (loaded.empty()) throw FileException("flights.txt contains no flights.");
        }
        catch (...) {
            for (size_t i = 0; i < loaded.size(); i++) delete loaded[i];
            throw;
        }
    }

    // 2. check the bookings.txt header
    ifstream bf("bookings.txt");
    string header;
    bool haveBookings = bf.is_open() && getline(bf, header);
    int newCounter = 1000, newRevenue = 0;
    if (haveBookings) {
        try {
            vector<string> h = split(trim(header), '|');
            if (h.size() != 2) throw FileException("bad header");
            newCounter = parseInt(h[0]);
            newRevenue = parseInt(h[1]);
        }
        catch (const ReservationException&) {
            for (size_t i = 0; i < loaded.size(); i++) delete loaded[i];
            throw FileException("bookings.txt header is corrupted.");
        }
    }

    // 3. commit
    clearBookings();
    if (!loaded.empty()) {
        for (size_t i = 0; i < flights.size(); i++) delete flights[i];
        flights.swap(loaded);
    }
    if (!haveBookings) return false;

    string line;
    while (getline(bf, line)) {
        line = trim(line);
        if (line.empty()) continue;
        try {
            restoreBooking(line);
        }
        catch (const ReservationException&) {
            skippedRecords++;
        }
    }
    bookingIDCounter = newCounter;
    totalRevenue = newRevenue;
    return true;
}

// ====================================================
//  MENU FUNCTIONS
// ====================================================
void printBanner(const string& title) {
    cout << "\n+====================================+\n";
    cout << "| " << left << setw(35) << title << "|\n";
    cout << "+====================================+\n";
}

void trySave(const ReservationSystem& rs) {
    try {
        rs.saveToFile();
        cout << "[INFO] Data saved to files.\n";
    }
    catch (const FileException& e) {
        cout << "[ERROR] " << e.what() << " Your changes are NOT saved.\n";
    }
}

void bookFlightMenu(ReservationSystem& rs) {
    cout << "\n+-----------------------------------+\n";
    cout << "|     CHOOSE FLIGHT TYPE            |\n";
    cout << "+-----------------------------------+\n";
    cout << "|  1. Domestic                      |\n";
    cout << "|  2. International                 |\n";
    cout << "+-----------------------------------+\n";
    int flightType = readInt("Enter your choice: ", 1, 2);

    vector<Flight*> available = rs.getFlightsByType(flightType);
    if (available.empty()) { cout << "No flights available.\n"; return; }
    displayRecords(available, flightType == 1 ? "AVAILABLE DOMESTIC FLIGHTS" : "AVAILABLE INTERNATIONAL FLIGHTS");

    int flightChoice = readInt("Enter flight number (0 = back): ", 0, (int)available.size());
    if (flightChoice == 0) return;
    Flight* sel = available[flightChoice - 1];

    int numPersons = readInt("How many persons? (1-10): ", 1, 10);

    cout << "\n+-----------------------------------+\n";
    cout << "|       SELECT CLASS                |\n";
    cout << "+-----------------------------------+\n";
    cout << "|  1. Business Class (Seats 1-25)   |\n";
    cout << "|  2. Economy Class  (Seats 26-110) |\n";
    cout << "+-----------------------------------+\n";
    int classType = readInt("Enter your choice: ", 1, 2);

    int free = (int)sel->getAvailableSeatNumbers(classType).size();
    if (free < numPersons) {
        cout << "Only " << free << " seat(s) left in that class on this flight.\n";
        return;
    }

    vector<Booking*> made;
    int groupFare = 0;
    try {
        for (int person = 0; person < numPersons; person++) {
            cout << "\n+----------------------------------------+\n";
            cout << "|  PERSON #" << (person + 1) << " of " << numPersons << "\n";
            cout << "+----------------------------------------+\n";

            vector<int> seatList = sel->getAvailableSeatNumbers(classType);
            cout << "Available Seats: ";
            for (size_t k = 0; k < seatList.size(); k++) {
                cout << seatList[k];
                if (seatList[k] % 6 == 0) cout << "(W)";
                cout << " ";
            }
            cout << "\n";

            int seatNo = 0;
            while (true) {                               // re-ask until the seat is valid
                seatNo = readInt("Select seat number: ", 1, TOTAL_SEATS);
                try {
                    sel->validateSeat(seatNo, classType);
                    break;
                }
                catch (const SeatException& e) {
                    cout << "  [!] " << e.what() << "\n";
                }
            }

            string nm = readText("Enter Name: ", "Name");
            string addr = readText("Enter Address: ", "Address");
            string nat = readText("Enter Nationality: ", "Nationality");
            string cnic = readCNIC("Enter CNIC (13 digits): ");
            int age = readInt("Enter Age: ", 0, 120);
            int bag = readInt("Enter Baggage (kg): ", 0, 100);

            string passport;
            int expiry = 0;
            if (flightType == 2) {
                while (true) {
                    passport = toUpper(readLine("Enter Passport No (7-9 letters/digits): "));
                    if (TravelDocument::isValidNumber(passport)) break;
                    cout << "  [!] Passport number must be 7-9 letters/digits.\n";
                }
                expiry = readInt("Passport expiry year: ", CURRENT_YEAR, CURRENT_YEAR + 20);
            }

            Booking* b = rs.createBooking(sel, classType, nm, addr, nat, cnic,
                age, bag, seatNo, passport, expiry);
            made.push_back(b);
            groupFare += b->getTotalFare();
            cout << "Seat " << seatNo << " booked for " << nm << "!\n";
        }
    }
    catch (const ReservationException& e) {
        cout << "\n[ERROR] " << e.what() << "\nBooking aborted - undoing this group.\n";
        for (size_t i = 0; i < made.size(); i++) rs.removeBooking(made[i]);
        return;
    }

    rs.applyGroupDiscount(numPersons, groupFare);

    cout << "\n+----------------------------------------+\n";
    cout << "|       BOOKING SUMMARY                  |\n";
    cout << "+----------------------------------------+\n";
    cout << "|  Total Persons: " << numPersons << "\n";
    if (numPersons >= 5) cout << "|  Group Discount (5%) applied\n";
    cout << "|  FINAL AMOUNT:  Rs. " << groupFare << "\n";
    cout << "+----------------------------------------+\n";

    cout << "\nPRINTING E-TICKETS...\n";
    for (size_t i = 0; i < made.size(); i++) printReceipt(*made[i]);

    trySave(rs);
    cout << "\nALL BOOKINGS COMPLETED SUCCESSFULLY!\n";
}

void offerTicketPrint(const vector<Booking*>& results) {
    if (results.empty()) return;
    int n = readInt("Print ticket for # (0 = none): ", 0, (int)results.size());
    if (n > 0) printReceipt(*results[n - 1]);
}

void checkReservationMenu(ReservationSystem& rs) {
    if (rs.getBookings().empty()) { cout << "No reservations found.\n"; return; }

    cout << "\n+-----------------------------------+\n";
    cout << "|    CHECK RESERVATION              |\n";
    cout << "+-----------------------------------+\n";
    cout << "|  1. Search by Booking ID          |\n";
    cout << "|  2. Search by Seat Number         |\n";
    cout << "|  3. Search by CNIC                |\n";
    cout << "|  4. Search by Name                |\n";
    cout << "+-----------------------------------+\n";
    int sc = readInt("Enter your choice: ", 1, 4);

    vector<Booking*> results;
    if (sc == 1) {
        Booking* b = rs.findBooking(readLine("Enter Booking ID: "));         // overload #1
        if (b) results.push_back(b);
    }
    else if (sc == 2) {
        int seat = readInt("Enter Seat Number: ", 1, TOTAL_SEATS);
        string fn = readLine("Enter Flight Number (blank = any flight): ");
        Booking* b = rs.findBooking(seat, fn);                               // overload #2
        if (b) results.push_back(b);
    }
    else if (sc == 3) {
        results = rs.findByCNIC(normalizeCNIC(readLine("Enter CNIC: ")));
    }
    else {
        results = rs.findByName(readLine("Enter Name: "));
    }

    if (results.empty()) { cout << "No reservation found.\n"; return; }
    displayRecords(results, "SEARCH RESULTS");
    offerTicketPrint(results);
}

void cancelMenu(ReservationSystem& rs) {
    if (rs.getBookings().empty()) { cout << "No bookings to cancel.\n"; return; }
    string id = readLine("Enter Booking ID to cancel: ");
    Booking* b = rs.findBooking(id);
    if (!b) throw NotFoundException("No booking found with ID " + id + ".");

    vector<Booking*> shown(1, b);
    displayRecords(shown, "BOOKING TO CANCEL");
    if (readInt("Are you sure? (1=Yes, 0=No): ", 0, 1) != 1) {
        cout << "Cancellation aborted.\n";
        return;
    }

    int origFare = 0, charge = 0, refund = 0;
    rs.cancelBooking(id, origFare, charge, refund);
    cout << "\n+----------------------------------------+\n";
    cout << "|    CANCELLATION DETAILS                |\n";
    cout << "+----------------------------------------+\n";
    cout << "|  Original Fare:      Rs. " << origFare << "\n";
    cout << "|  Cancellation (10%): Rs. " << charge << "\n";
    cout << "|  REFUND AMOUNT:      Rs. " << refund << "\n";
    cout << "+----------------------------------------+\n";
    cout << "Booking cancelled successfully! Seat is available again.\n";
    trySave(rs);
}

void viewAllMenu(ReservationSystem& rs) {
    if (rs.getBookings().empty()) { cout << "No bookings available.\n"; return; }
    cout << "\n  Sort by: 1) Booking order  2) Fare (high to low)  3) Name  4) Booking ID\n";
    int mode = readInt("Enter your choice: ", 1, 4);
    vector<Booking*> sorted = rs.sortedBookings(mode);
    displayRecords(sorted, "ALL BOOKINGS");
    cout << "\n  Total bookings : " << Booking::getTotalBookings() << "   (static counter)\n";
    cout << "  Total Revenue  : Rs. " << rs.getTotalRevenue() << "\n";
}

void loadMenu(ReservationSystem& rs) {
    int skipped = 0;
    if (rs.loadFromFile(skipped))
        cout << "\n[INFO] Data loaded successfully from files.\n";
    else
        cout << "\n[INFO] No saved bookings found (flights loaded if flights.txt exists).\n";
    if (skipped > 0)
        cout << "[WARNING] " << skipped << " damaged/conflicting record(s) were skipped.\n";
}

// =====================================================================
//  MAIN
// =====================================================================
int main() {
    ReservationSystem rs;

    cout << "\n+========================================+\n";
    cout << "|                                        |\n";
    cout << "|     FLY SKY PAKISTAN                   |\n";
    cout << "|     RESERVATION SYSTEM                 |\n";
    cout << "|                                        |\n";
    cout << "+========================================+\n";

    try {
        int skipped = 0;
        if (rs.loadFromFile(skipped)) cout << "\n[INFO] Previous data loaded successfully.\n";
        else cout << "\n[INFO] No saved data found. Starting fresh.\n";
        if (skipped > 0) cout << "[WARNING] " << skipped << " record(s) could not be restored.\n";
    }
    catch (const ReservationException& e) {
        cout << "\n[ERROR] " << e.what() << "\n[INFO] Starting with default flights and no bookings.\n";
    }

    int choice = 0;
    try {
        do {
            cout << "\n+====================================+\n";
            cout << "|         MAIN MENU                  |\n";
            cout << "+====================================+\n";
            cout << "|  1. Book Flight                    |\n";
            cout << "|  2. Check Reservation              |\n";
            cout << "|  3. Cancel Booking                 |\n";
            cout << "|  4. View All Bookings              |\n";
            cout << "|  5. Save Data to File              |\n";
            cout << "|  6. Load Data from File            |\n";
            cout << "|  7. Exit                           |\n";
            cout << "+====================================+\n";
            choice = readInt("Enter your choice: ", 1, 7);

            try {
                switch (choice) {
                case 1: bookFlightMenu(rs);       break;
                case 2: checkReservationMenu(rs); break;
                case 3: cancelMenu(rs);           break;
                case 4: viewAllMenu(rs);          break;
                case 5:
                    rs.saveToFile();
                    cout << "\n[INFO] Saved to flights.txt and bookings.txt.\n";
                    break;
                case 6: loadMenu(rs);             break;
                case 7:
                    rs.saveToFile();
                    cout << "\n[INFO] Data auto-saved on exit.\n";
                    cout << "\nThank you for using Fly Sky Pakistan!\nHave a safe flight!\n\n";
                    break;
                }
            }
            catch (const ReservationException& e) {
                cout << "\n[ERROR] " << e.what() << "\n";
            }
        } while (choice != 7);
    }
    catch (const EndOfInput&) {
        cout << "\n[INFO] Input closed - saving and exiting.\n";
        try { rs.saveToFile(); }
        catch (const ReservationException&) {}
    }
    return 0;
}
