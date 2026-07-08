

#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <stdexcept>
#include <memory>


// Product

class Product {
public:
    int id;
    std::string name;   // FIX: std::string owns/manages its own buffer;
                         // copies are deep copies, so no double free is
                         // possible even if a Product is copied.
    double unitPrice;
    int stock;

    Product(int id_, std::string name_, double price_, int stock_)
        : id(id_), name(std::move(name_)), unitPrice(price_), stock(stock_) {}

    // No user-defined destructor / copy / move needed at all: the compiler
    // generated ones are correct and safe because every member manages
    // itself (RAII all the way down, "Rule of Zero").

    void restock(int qty) {
        stock += qty;
    }

    bool reduceStock(int qty) {
        if (stock < qty) return false;
        stock -= qty;
        return true;
    }
};
// Order
struct Order {
    int orderId;
    Product* product;   // non-owning observer pointer: the Catalog uniquely
                         // owns every Product for the whole program lifetime,
                         // so Orders may safely reference one without owning
                         // it. This is not a leak/dangling risk because the
                         // Product always outlives every Order that points
                         // to it.
    int quantity;
    double lineTotal;
};

// ---------------------------------------------------------------------------
// Customer
// ---------------------------------------------------------------------------
class Customer {
public:
    int id;
    std::string name;
    std::vector<std::unique_ptr<Order>> orders; // FIX: vector + unique_ptr
                                                 // replaces the manually
                                                 // managed Order** array.
                                                 // Growth (push_back) and
                                                 // destruction are both
                                                 // handled automatically.

    Customer(int id_, std::string name_)
        : id(id_), name(std::move(name_)) {}

    void addOrder(std::unique_ptr<Order> order) {
        orders.push_back(std::move(order)); // ownership transferred, no leak
    }

    double totalSpent() const {
        double sum = 0.0;
        for (const auto& order : orders) {
            sum += order->lineTotal;
        }
        return sum;
    }
};

// ---------------------------------------------------------------------------
// Discount / tax business rules (CORE LOGIC — unchanged from the original)
// ---------------------------------------------------------------------------
static double applyDiscountTiers(double subtotal, int quantity) {
    double discountRate = 0.0;
    if (quantity >= 50) discountRate = 0.15;
    else if (quantity >= 20) discountRate = 0.10;
    else if (quantity >= 10) discountRate = 0.05;
    return subtotal * (1.0 - discountRate);
}

static double applyTax(double amount) {
    const double TAX_RATE = 0.07;
    return amount * (1.0 + TAX_RATE);
}

// ---------------------------------------------------------------------------
// Catalog: manages the master list of products
// ---------------------------------------------------------------------------
class Catalog {
public:
    std::vector<std::unique_ptr<Product>> products; // FIX: unique_ptr means
                                                      // the destructor is
                                                      // generated for free
                                                      // and correct even if
                                                      // an exception unwinds
                                                      // through here.

    Product* addProduct(int id, std::string name, double price, int stock) {
        products.push_back(std::make_unique<Product>(id, std::move(name), price, stock));
        return products.back().get(); // caller gets a non-owning view
    }

    Product* findById(int id) {
        for (auto& p : products) {
            if (p->id == id) return p.get();
        }
        return nullptr; // caller must check
    }
};

// ---------------------------------------------------------------------------
// Order creation
// ---------------------------------------------------------------------------

// FIX: returns an owned Product by value via unique_ptr instead of the
// address of a local (stack) variable. No more dangling pointer — the
// Product stays alive for as long as the caller holds the unique_ptr.
std::unique_ptr<Product> buildPromoProduct(int id, std::string name, double price) {
    return std::make_unique<Product>(id, std::move(name), price, 9999);
}

// FIX: returns std::unique_ptr<Order>. On failure it returns nullptr instead
// of a pointer to memory it already freed, so there is no way for a caller
// to accidentally use-after-free or double-free the result.
std::unique_ptr<Order> createOrder(int orderId, Product* product, int quantity) {
    if (!product) {
        throw std::invalid_argument("Unknown product");
    }

    if (!product->reduceStock(quantity)) {
        // Not enough stock: nothing was allocated yet, so there is nothing
        // to clean up. Signal failure unambiguously with nullptr.
        return nullptr;
    }

    auto order = std::make_unique<Order>();
    order->orderId = orderId;
    order->product = product;
    order->quantity = quantity;

    double subtotal = product->unitPrice * quantity;
    double discounted = applyDiscountTiers(subtotal, quantity);
    order->lineTotal = applyTax(discounted);
    return order;
}

// ---------------------------------------------------------------------------
// Batch processing
// ---------------------------------------------------------------------------
struct BatchLineItem {
    int productId;
    int quantity;
};

void processBatch(Catalog& catalog, Customer& customer,
                   const std::vector<BatchLineItem>& items, int& orderIdSeq) {
    for (const auto& item : items) {
        Product* product = catalog.findById(item.productId);

        std::unique_ptr<Order> order = createOrder(orderIdSeq++, product, item.quantity);

        if (!order) {
            // FIX: createOrder() already reports failure via nullptr, so we
            // simply skip this line item. No double free, no use-after-free.
            continue;
        }

        customer.addOrder(std::move(order)); // ownership moves to the customer
    }
}

// ---------------------------------------------------------------------------
// Reporting (core business logic — unchanged from the original)
// ---------------------------------------------------------------------------
std::string generateReceipt(const Customer& customer) {
    std::ostringstream out;
    out << "Receipt for " << customer.name << " (Customer #" << customer.id << ")\n";
    out << "-----------------------------------------\n";
    for (const auto& o : customer.orders) {
        out << "  Order #" << o->orderId
            << " | Product: " << o->product->name
            << " x" << o->quantity
            << " = $" << o->lineTotal << "\n";
    }
    out << "-----------------------------------------\n";
    out << "TOTAL: $" << customer.totalSpent() << "\n";
    return out.str();
}

// ---------------------------------------------------------------------------
// main simulates one production run of the engine
// ---------------------------------------------------------------------------
int main() {
    Catalog catalog;
    catalog.addProduct(1, "Widget-A", 9.99, 100);
    catalog.addProduct(2, "Widget-B", 24.50, 40);
    catalog.addProduct(3, "Widget-C", 3.25, 5); // low stock on purpose

    Customer customer(1001, "Acme Corp");

    std::vector<BatchLineItem> items = {
        {1, 12},   // qualifies for 5% tier
        {2, 25},   // qualifies for 10% tier
        {3, 50},   // exceeds stock (only 5 in stock) -> now safely skipped
    };

    int orderIdSeq = 1;

    try {
        processBatch(catalog, customer, items, orderIdSeq);
    } catch (const std::exception& e) {
        std::cerr << "Batch processing failed: " << e.what() << std::endl;
        return 1;
    }

    std::cout << generateReceipt(customer);

    // FIX: promo is now a real, owned object — no dangling pointer.
    std::unique_ptr<Product> promo = buildPromoProduct(99, "Flash-Sale-Widget", 1.00);
    std::cout << "Promo product: " << promo->name
              << " @ $" << promo->unitPrice << std::endl;

    return 0;
}
