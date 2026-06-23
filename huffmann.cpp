#include<bits/stdc++.h>
using namespace std;

//defining the structure of a node in the Huffman tree
struct Node
{
    char symbol;
    int freq;
    Node *left,*right;
    bool isLeaf;

    Node(char ch,int f, bool leaf)
    {
        symbol = ch;
        freq = f;
        left = right = NULL;
        isLeaf = leaf;
    }
};

// comparator for the nodes in the priority-queue
struct cmp
{    
    bool operator()(Node* a, Node* b) const 
    {
        if(a->freq != b->freq)
            return a->freq > b->freq; // min-heap by freq

        // when frequencies are equal, prioritize leaf nodes by character value
        if(a->isLeaf && b->isLeaf)
            return a->symbol > b->symbol;
        if(a->isLeaf) return false;
        if(b->isLeaf) return true;
        return false;
    }
};

void freeTree(Node* root)
{
    if(root == NULL)
        return;

    freeTree(root->left);
    freeTree(root->right);
    delete root;
}

void generateHuffmanCodes(Node* root, string code, unordered_map<char,string> &huffmanCode)
{
    if(root == NULL)
        return;

    if(root->isLeaf)
    {
        // If the tree has only one symbol, assign a non-empty code (e.g. "0")
        if(code.empty()) code = "0";
        huffmanCode[root->symbol] = code;
        return;
    }

    generateHuffmanCodes(root->left, code + "0", huffmanCode);
    generateHuffmanCodes(root->right, code + "1", huffmanCode);
}

vector<unsigned char> packBits(const string& bitString, int &paddingBits)
{
    vector<unsigned char> packed;
    int len = bitString.length();

    // how many extra bits are needed to make length a multiple of 8
    paddingBits = (8 - (len % 8)) % 8;

    // padding the bitstring with 0s at the end so it's a multiple of 8
    string padded = bitString + string(paddingBits, '0');

    for(int i = 0; i < (int)padded.length(); i += 8)
    {
        unsigned char byte = 0;
        for(int j = 0; j < 8; j++)
        {
            byte <<= 1;                      // shift left to make room
            if(padded[i+j] == '1')
                byte |= 1;                    // set the bit if it's '1'
        }
        packed.push_back(byte);
    }

    return packed;
}

void saveCompressed(const string& filename, const vector<unsigned char>& packedData, int paddingBits, int originalSize, const map<char,int>& freq)
{
    ofstream outFile(filename, ios::binary);
    
    if(!outFile.is_open())
    {
        cout<<"Error creating compressed file!"<<endl;
        return;
    }

    // Write metadata
    outFile.write((char*)&originalSize, sizeof(int));      // original file size
    outFile.write((char*)&paddingBits, sizeof(int));        // padding bits
    
    // Write frequency table size
    int freqSize = freq.size();
    outFile.write((char*)&freqSize, sizeof(int));
    
    // Write frequency table (symbol and count)
    for(auto& p : freq)
    {
        outFile.write((char*)&p.first, sizeof(char));
        outFile.write((char*)&p.second, sizeof(int));
    }
    
    // Write packed data size
    int packedSize = packedData.size();
    outFile.write((char*)&packedSize, sizeof(int));
    
    // Write packed data
    outFile.write((char*)packedData.data(), packedSize);
    
    outFile.close();
    cout<<"Compressed file saved as: "<<filename<<endl;
}

Node* buildHuffmanTree(const map<char,int>& freq)
{
    priority_queue<Node*,vector<Node*>,cmp> pq;
    
    for(auto it : freq)
    {
        pq.push(new Node(it.first, it.second, true));
    }
    
    while(pq.size() > 1)
    {
        Node *left = pq.top(); 
        pq.pop();
        Node *right = pq.top(); 
        pq.pop();

        Node *parent = new Node('\0', left->freq + right->freq, false);
        parent->left = left;
        parent->right = right;
        pq.push(parent);
    }
    
    return pq.top();
}

string unpackBits(const vector<unsigned char>& packedData, int paddingBits)
{
    string bitString = "";
    
    for(unsigned char byte : packedData)
    {
        for(int i = 7; i >= 0; i--)
        {
            bitString += ((byte >> i) & 1) ? '1' : '0';
        }
    }
    
    // Remove padding bits from the end
    if(paddingBits > 0)
    {
        bitString = bitString.substr(0, bitString.length() - paddingBits);
    }
    
    return bitString;
}

string decodeText(Node* root, const string& encodedText, int originalSize = -1)
{
    string decodedText = "";
    if(root == NULL) return decodedText;

    // Special-case: if tree contains only one symbol (root is leaf),
    // repeat that symbol originalSize times.
    if(root->isLeaf)
    {
        if(originalSize >= 0)
            return string(originalSize, root->symbol);
        // fallback: decode from bits if originalSize not provided
        return decodedText;
    }

    Node* current = root;

    for(char bit : encodedText)
    {
        if(bit == '0')
            current = current->left;
        else
            current = current->right;

        if(current && current->isLeaf)
        {
            decodedText += current->symbol;
            current = root;
        }
    }
    
    return decodedText;
}

void loadAndDecompress(const string& filename, const string& outFilename)
{
    ifstream inFile(filename, ios::binary);
    
    if(!inFile.is_open())
    {
        cout<<"Error opening compressed file!"<<endl;
        return;
    }
    
    int originalSize, paddingBits, freqSize;
    
    inFile.read((char*)&originalSize, sizeof(int));
    inFile.read((char*)&paddingBits, sizeof(int));
    inFile.read((char*)&freqSize, sizeof(int));
    
    map<char,int> freq;
    for(int i = 0; i < freqSize; i++)
    {
        char ch;
        int count;
        inFile.read((char*)&ch, sizeof(char));
        inFile.read((char*)&count, sizeof(int));
        freq[ch] = count;
    }
    
    int packedSize;
    inFile.read((char*)&packedSize, sizeof(int));
    
    vector<unsigned char> packedData(packedSize);
    inFile.read((char*)packedData.data(), packedSize);
    
    inFile.close();
    
    cout<<"Original Size: "<<originalSize<<" bytes"<<endl;
    cout<<"Packed Size: "<<packedSize<<" bytes"<<endl;
    cout<<"Padding Bits: "<<paddingBits<<endl;
    
    // Rebuild Huffman tree and decode
    Node* root = buildHuffmanTree(freq);
    string encodedText = unpackBits(packedData, paddingBits);
    string decodedText = decodeText(root, encodedText, originalSize);
    
    // Save decompressed text to file
    ofstream outFile(outFilename, ios::binary);
    outFile << decodedText;
    outFile.close();
    freeTree(root);
    
    cout<<"Decompressed file saved as: "<<outFilename<<endl;
    cout<<"Decompressed size: "<<decodedText.size()<<" bytes"<<endl;
}

// Compress an input file and write compressed output
void compressFile(const string& inPath, const string& outPath)
{
    ifstream file(inPath, ios::binary);

    if(!file.is_open())
    {
        cout<<"Error opening file: "<<inPath<<endl;
        return;
    }

    string text((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    file.close();

    if(text.empty())
    {
        cout<<"Input file is empty: "<<inPath<<endl;
        return;
    }

    map<char,int> freq;
    for(char ch : text)
        freq[ch]++;

    Node* root = buildHuffmanTree(freq);
    unordered_map<char,string> huffmanCode;
    generateHuffmanCodes(root, "", huffmanCode);

    string encodedText = "";
    for(char ch : text)
        encodedText += huffmanCode[ch];

    int paddingBits = 0;
    vector<unsigned char> packedData = packBits(encodedText, paddingBits);

    int packedSize = (int)packedData.size();
    int originalSize = (int)text.size();
    int encodedSize = (int)encodedText.size();

    cout<<"Original Size: "<<originalSize<<" bytes"<<endl;
    cout<<"Encoded Size: "<<encodedSize<<" bits"<<endl;
    cout<<"Packed Size: "<<packedSize<<" bytes"<<endl;
    cout<<"Padding Bits: "<<paddingBits<<endl;

    saveCompressed(outPath, packedData, paddingBits, originalSize, freq);
    freeTree(root);
}

int main(int argc, char* argv[])
{
    if(argc < 3)
    {
        cout<<"Usage:\n  "<<argv[0]<<" compress <input> [output]\n  "<<argv[0]<<" decompress <input> [output]"<<endl;
        return 1;
    }

    string mode = argv[1];
    string input = argv[2];
    string output;

    if(mode == "compress")
    {
        if(argc >= 4) output = argv[3];
        else output = input + string(".compressed");
        compressFile(input, output);
        cout<<"Compression complete: "<<output<<endl;
    }
    else if(mode == "decompress")
    {
        if(argc >= 4) output = argv[3];
        else output = input + string(".decompressed.txt");
        loadAndDecompress(input, output);
    }
    else
    {
        cout<<"Unknown mode: "<<mode<<"\nUse 'compress' or 'decompress'"<<endl;
        return 1;
    }

    return 0;
}