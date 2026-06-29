#include <iostream>
#include <fstream>
#include <queue>
#include <unordered_map>
#include <string>
#include <vector>

using namespace std;

// --- 1. The Tree Node ---
struct Node {
    char ch;
    int freq;
    Node* left;
    Node* right;

    Node(char c, int f) {
        ch = c;
        freq = f;
        left = nullptr;
        right = nullptr;
    }
};

// --- 2. The Min-Heap Comparator ---
struct Compare {
    bool operator()(Node* a, Node* b) {
        return a->freq > b->freq;
    }
};

// --- 3. Build the Tree ---
Node* buildTree(unordered_map<char, int>& freq) {
    priority_queue<Node*, vector<Node*>, Compare> minHeap;
    for (auto& pair : freq) {
        minHeap.push(new Node(pair.first, pair.second));
    }
    while (minHeap.size() > 1) {
        Node* left = minHeap.top(); minHeap.pop();
        Node* right = minHeap.top(); minHeap.pop();
        Node* parent = new Node('\0', left->freq + right->freq);
        parent->left = left;
        parent->right = right;
        minHeap.push(parent);
    }
    return minHeap.empty() ? nullptr : minHeap.top();
}

// --- 4. Generate Codes ---
void generateCodes(Node* root, string code, unordered_map<char, string>& codes) {
    if (!root) return;
    if (!root->left && !root->right) {
        codes[root->ch] = code;
        return;
    }
    generateCodes(root->left, code + "0", codes);
    generateCodes(root->right, code + "1", codes);
}

// --- 5. COMPRESSION ENGINE ---
void compressFile(const string& inputFile, const string& outputFile) {
    ifstream inFile(inputFile, ios::binary);
    if (!inFile) { cerr << "Error: Cannot open input file.\n"; return; }

    // Read file and build frequency map
    string text((istreambuf_iterator<char>(inFile)), istreambuf_iterator<char>());
    inFile.close();
    
    if (text.empty()) { cerr << "File is empty.\n"; return; }

    unordered_map<char, int> freq;
    for (char c : text) freq[c]++;

    // Build tree and codes
    Node* root = buildTree(freq);
    unordered_map<char, string> codes;
    generateCodes(root, "", codes);

    ofstream outFile(outputFile, ios::binary);
    
    // INTERVIEW POINT: Writing the File Header
    // 1. Write total characters
    size_t totalChars = text.size();
    outFile.write(reinterpret_cast<const char*>(&totalChars), sizeof(totalChars));
    
    // 2. Write frequency map size
    size_t mapSize = freq.size();
    outFile.write(reinterpret_cast<const char*>(&mapSize), sizeof(mapSize));
    
    // 3. Write the actual map (character + frequency)
    for (auto& pair : freq) {
        outFile.write(&pair.first, sizeof(pair.first));
        outFile.write(reinterpret_cast<const char*>(&pair.second), sizeof(pair.second));
    }

    // Packing bits
    string fake_binary = "";
    for (char c : text) fake_binary += codes[c];

    unsigned char real_byte = 0;
    int bit_count = 0;

    for (char bit : fake_binary) {
        real_byte = (real_byte << 1) | (bit == '1' ? 1 : 0);
        bit_count++;
        if (bit_count == 8) {
            outFile.write(reinterpret_cast<const char*>(&real_byte), 1);
            real_byte = 0;
            bit_count = 0;
        }
    }
    if (bit_count > 0) {
        real_byte = real_byte << (8 - bit_count);
        outFile.write(reinterpret_cast<const char*>(&real_byte), 1);
    }
    
    outFile.close();
    cout << "[SUCCESS] File compressed. Original: " << totalChars << " bytes.\n";
}

// --- 6. DECOMPRESSION ENGINE ---
void decompressFile(const string& inputFile, const string& outputFile) {
    ifstream inFile(inputFile, ios::binary);
    if (!inFile) { cerr << "Error: Cannot open compressed file.\n"; return; }

    // INTERVIEW POINT: Reading the File Header
    size_t totalChars;
    inFile.read(reinterpret_cast<char*>(&totalChars), sizeof(totalChars));

    size_t mapSize;
    inFile.read(reinterpret_cast<char*>(&mapSize), sizeof(mapSize));

    unordered_map<char, int> freq;
    for (size_t i = 0; i < mapSize; i++) {
        char ch;
        int f;
        inFile.read(&ch, sizeof(ch));
        inFile.read(reinterpret_cast<char*>(&f), sizeof(f));
        freq[ch] = f;
    }

    // Rebuild the exact same tree from the saved header
    Node* root = buildTree(freq);
    if (!root) { cerr << "Error rebuilding tree.\n"; return; }

    ofstream outFile(outputFile, ios::binary);
    Node* curr = root;
    size_t charsWritten = 0;
    unsigned char byte;

    // Read the packed bits and traverse the tree
    while (inFile.read(reinterpret_cast<char*>(&byte), 1)) {
        // Read each bit from the byte (left to right)
        for (int i = 7; i >= 0; i--) {
            int bit = (byte >> i) & 1;
            
            if (bit == 0) curr = curr->left;
            else curr = curr->right;

            // When we hit a leaf node, we found the character!
            if (!curr->left && !curr->right) {
                outFile.put(curr->ch);
                charsWritten++;
                curr = root; // Reset to top of tree for next character

                // Stop exactly when we hit the original file size (ignores padding)
                if (charsWritten == totalChars) {
                    inFile.close();
                    outFile.close();
                    cout << "[SUCCESS] File fully decompressed to " << outputFile << "\n";
                    return;
                }
            }
        }
    }
}

// --- 7. CLI Engine ---
int main(int argc, char* argv[]) {
    if (argc != 4) {
        cout << "Usage:\n";
        cout << "  Compress:   ./huffman -c <input.txt> <output.bin>\n";
        cout << "  Decompress: ./huffman -d <input.bin> <output.txt>\n";
        return 1;
    }

    string flag = argv[1];
    string inputFile = argv[2];
    string outputFile = argv[3];

    if (flag == "-c") {
        cout << "Compressing...\n";
        compressFile(inputFile, outputFile);
    } else if (flag == "-d") {
        cout << "Decompressing...\n";
        decompressFile(inputFile, outputFile);
    } else {
        cout << "Invalid flag. Use -c to compress or -d to decompress.\n";
    }

    return 0;
}