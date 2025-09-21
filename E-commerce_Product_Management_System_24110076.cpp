#include <bits/stdc++.h>
using namespace std;

// ecommerce.cpp
// Compile: g++ -std=c++17 ecommerce.cpp -o ecommerce

/* =========================
   OOA Summary (short)
   =========================
   Objects (classes):
   - Product (base class)
     attributes: id, name, price, stock
     methods: display(), updateStock(), getId(), getPrice()

   - Electronics (derived from Product)
     attributes: warrantyMonths, extraFee
     methods: display() override, updateStock() override

   - Discountable (abstract interface)
     pure virtual: applyDiscount(rate) -> double

   - InventoryList<T> (template)
     methods: add(), remove(), findById(), listAll()

   - ShoppingCart
     attributes: InventoryList<shared_ptr<Product>> items, total
     methods: addProduct(product), removeProduct(product), applyDiscountViaInterface()
     operator+=(shared_ptr<Product>) adds product to cart (updates total & qty)

   - Order
     attributes: orderId, vector<items>, totalAmount
     methods: checkout(cart), displayOrder()

   - Customer
     attributes: customerId, name, vector<orders>, shared_ptr<ShoppingCart>
     methods: openCart(), placeOrder()

   Notes:
   - Use shared_ptr<Product> so ShoppingCart can store base/derived polymorphically.
   - ShoppingCart uses InventoryList<shared_ptr<Product>> as its backing container.
*/

///////////////////////////
// Abstract interface: Discountable
///////////////////////////
struct Discountable {
    virtual ~Discountable() = default;
    // Returns discounted price (or amount saved), design decision: returns final price after discount
    virtual double applyDiscount(double rate) = 0;
};

///////////////////////////
// Product (base class)
///////////////////////////
class Product : public Discountable, public enable_shared_from_this<Product> {
protected:
    int id;
    string name;
    double price;
    int stock;

public:
    Product(int id_, const string& name_, double price_, int stock_)
        : id(id_), name(name_), price(price_), stock(stock_) {}

    virtual ~Product() = default;

    virtual void display() const {
        cout << "Product[" << id << "] " << name << " Price: " << price << " Stock: " << stock << "\n";
    }

    virtual bool updateStock(int delta) {
        if (stock + delta < 0) return false;
        stock += delta;
        return true;
    }

    int getId() const { return id; }
    double getPrice() const { return price; }
    int getStock() const { return stock; }
    string getName() const { return name; }

    // Discountable interface: base product applies simple percentage discount
    double applyDiscount(double rate) override {
        if (rate < 0.0) rate = 0.0;
        if (rate > 1.0) rate = 1.0;
        double discounted = price * (1.0 - rate);
        // Optionally update price or return discounted value; here return final price
        return discounted;
    }

    // == operator compares by id (uniqueness)
    bool operator==(const Product& other) const {
        return this->id == other.id;
    }
};

///////////////////////////
// Electronics (derived)
///////////////////////////
class Electronics : public Product {
private:
    int warrantyMonths;
    double extraFee; // e.g., environmental fee added to price

public:
    Electronics(int id_, const string& name_, double price_, int stock_, int warrantyMonths_, double extraFee_)
        : Product(id_, name_, price_, stock_), warrantyMonths(warrantyMonths_), extraFee(extraFee_) {}

    void display() const override {
        cout << "Electronics[" << id << "] " << name << " Price: " << price
             << " Fee: " << extraFee << " Warranty: " << warrantyMonths
             << " Stock: " << stock << "\n";
    }

    bool updateStock(int delta) override {
        // Custom rules for electronics could be added
        return Product::updateStock(delta);
    }

    // Override discount: electronics might have a max discount cap (e.g., not more than 30%)
    double applyDiscount(double rate) override {
        double capped = min(rate, 0.30); // cap at 30%
        return price * (1.0 - capped) + extraFee;
    }
};

///////////////////////////
// Template: InventoryList<T>
///////////////////////////
template <typename T>
class InventoryList {
private:
    vector<T> items;
public:
    void add(const T& item) {
        items.push_back(item);
    }

    // remove by predicate (id match function should be provided by T)
    template <typename Pred>
    bool remove_if(Pred p) {
        auto it = remove_if(items.begin(), items.end(), p);
        if (it != items.end()) {
            items.erase(it, items.end());
            return true;
        }
        return false;
    }

    // find by arbitrary predicate
    template <typename Pred>
    T find_if(Pred p) const {
        for (auto& it : items) {
            if (p(it)) return it;
        }
        return T(); // requires T to have default constructor; for pointers this returns nullptr
    }

    vector<T>& all() { return items; }
    const vector<T>& all() const { return items; }

    void listAll() const {
        cout << "Inventory list:\n";
        for (const auto& it : items) {
            if constexpr (is_pointer<T>::value) {
                if (it) it->display();
            } else {
                it->display();
            }
        }
    }
};

///////////////////////////
// ShoppingCart
///////////////////////////
class ShoppingCart : public Discountable {
private:
    // store product + quantity mapping - store as pair(shared_ptr<Product>, qty)
    vector<pair<shared_ptr<Product>, int>> items;
    double total = 0.0;

public:
    ShoppingCart() = default;

    // operator += to add one product (default qty 1)
    ShoppingCart& operator+=(const shared_ptr<Product>& p) {
        if (!p) {
            cout << "[Cart] null product\n";
            return *this;
        }
        if (p->getStock() <= 0) {
            cout << "[Cart] product out of stock: " << p->getName() << "\n";
            return *this;
        }
        // try to decrement stock (simulate reserving)
        if (!p->updateStock(-1)) {
            cout << "[Cart] cannot reserve product\n";
            return *this;
        }
        // find existing
        for (auto& pr : items) {
            if (pr.first->getId() == p->getId()) {
                pr.second += 1;
                total += p->getPrice();
                return *this;
            }
        }
        items.push_back({p, 1});
        total += p->getPrice();
        return *this;
    }

    bool removeProduct(int productId) {
        for (size_t i=0;i<items.size();++i) {
            if (items[i].first->getId() == productId) {
                // return stock for removed quantity
                items[i].first->updateStock(items[i].second);
                total -= items[i].first->getPrice() * items[i].second;
                items.erase(items.begin()+i);
                return true;
            }
        }
        return false;
    }

    void displayCart() const {
        cout << "Cart contents:\n";
        for (const auto& pr : items) {
            cout << " - " << pr.first->getName() << " x" << pr.second << " unitPrice:" << pr.first->getPrice() << "\n";
        }
        cout << "Total: " << total << "\n";
    }

    double getTotal() const { return total; }

    // apply discount to the whole cart (returns new total after discount)
    double applyDiscount(double rate) override {
        double discounted = total * (1.0 - rate);
        return discounted;
    }
};

///////////////////////////
// Order
///////////////////////////
class Order {
private:
    static int nextOrderId;
    int orderId;
    vector<pair<shared_ptr<Product>, int>> items;
    double totalAmount;

public:
    Order(): orderId(nextOrderId++), totalAmount(0.0) {}

    void checkoutFromCart(const ShoppingCart& cart, const vector<pair<shared_ptr<Product>, int>>& cartItems) {
        // simple copy (in real system would move/reserve)
        items = cartItems;
        totalAmount = cart.getTotal();
    }

    void displayOrder() const {
        cout << "Order #" << orderId << "\n";
        for (auto& it : items) {
            cout << "  " << it.first->getName() << " x" << it.second << "\n";
        }
        cout << "Total: " << totalAmount << "\n";
    }
};
int Order::nextOrderId = 1;

///////////////////////////
// Customer
///////////////////////////
class Customer {
private:
    int customerId;
    string name;
    vector<Order> orders;
    shared_ptr<ShoppingCart> cart;

public:
    Customer(int cid, const string& n) : customerId(cid), name(n) {
        cart = make_shared<ShoppingCart>();
    }

    shared_ptr<ShoppingCart> getCart() { return cart; }

    void placeOrder() {
        // in real life we would create an Order from cart items and clear cart
        cout << "[Customer] placing order (demo)\n";
        // TODO: move cart contents into an Order
    }

    void displayCustomer() const {
        cout << "Customer: " << name << " (ID: " << customerId << ")\n";
    }
};

///////////////////////////
// Demonstration / Tests in main()
///////////////////////////
int main() {
    cout << "E-commerce system demo\n\n";

    // Create inventory (template usage)
    InventoryList<shared_ptr<Product>> inventory;
    auto p1 = make_shared<Product>(1, "Book", 12.5, 10);
    auto p2 = make_shared<Electronics>(2, "Headphones", 55.0, 5, 24, 2.5);
    auto p3 = make_shared<Product>(3, "Pen", 1.2, 100);

    inventory.add(p1);
    inventory.add(p2);
    inventory.add(p3);

    inventory.listAll();

    // Compare products (operator ==)
    cout << "\nCompare product p1 and p3 by id (operator== compares id): ";
    cout << ( (*p1 == *p3) ? "Equal" : "Not equal" ) << "\n";

    // Create a customer and cart
    Customer cust(101, "Alice");
    auto cart = cust.getCart();

    // Add products to cart using operator +=
    *cart += p1; // add Book
    *cart += p2; // add Headphones
    *cart += p2; // add another Headphones (stocks will decrease)

    // Attempt to add out-of-stock product (simulate by exhausting stock)
    // remove manually to push stock to 0 for demonstration
    // (not necessary here - just show messages occur if stock is 0)
    cart->displayCart();

    // Apply discount polymorphically via Discountable interface:
    double cartDiscountRate = 0.10; // 10% off
    double newTotal = cart->applyDiscount(cartDiscountRate);
    cout << "Cart total after " << cartDiscountRate*100 << "% discount: " << newTotal << "\n";

    // Inventory reuse: list current inventory to see updated stocks
    cout << "\nInventory after adding to cart (stocks decreased by reservation):\n";
    inventory.listAll();

    // Remove product from cart
    cout << "\nRemoving product id=2 (Headphones) from cart\n";
    cart->removeProduct(2);
    cart->displayCart();

    // demo operator overloads and template find
    cout << "\nFind product id=1 in inventory (using template search):\n";
    auto found = inventory.find_if([&](shared_ptr<Product> pr){ return pr && pr->getId() == 1; });
    if (found) found->display();

    cout << "\nDemo complete.\n";
    return 0;
}
