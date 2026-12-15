#include <iostream>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <chrono>
#include <omp.h>
#include <vector>
using namespace std;
using Clock = std::chrono::steady_clock;
int main()
{
    ///Accedo al file di testo
    fstream MyFileBuf;
    MyFileBuf.open("eng_news_2025_300K-sentences.txt", ios::in);
    string phrase;
    ///Instaurazione hash map per ricavare e contare glii unigrams, i bigrams e i trigrams
    unordered_map<string,int> unigrams_char;
    unordered_map<string,int> bigrams_char;
    unordered_map<string,int> trigrams_char;
    unordered_map<string,int> unigrams_word;
    unordered_map<string,int> bigrams_word;
    unordered_map<string,int> trigrams_word;
    string bigram_string;
    string trigrams_string;
    string prev1,prev2;
    string word;
    ///Processo di normalizzazione del testo
    string clean;
    string sentence;
    size_t tab_pos;
    vector<string>lines;
    while (std::getline(MyFileBuf, phrase))
    {
        lines.push_back(phrase);
    }
    vector<string>cleaned_lines(lines.size());
    auto t0 = Clock::now();
    for (int j=0;j<cleaned_lines.size();++j){
        clean.clear();
        tab_pos = lines[j].find('\t'); ///Trovo il simbolo di tabulazione per eliminarlo
        if (tab_pos != string::npos)
        {
            sentence = lines[j].substr(tab_pos + 1);
            for (size_t i=0;i<sentence.length();i++)
                if ((sentence[i]>='A' && sentence[i]<='Z')||(sentence[i]>='a' && sentence[i]<='z'))
                    clean += static_cast<char>(tolower(sentence[i])); ///Rendo le maiuscole minuscole
                else if (sentence[i]==' ' && !clean.empty() && clean.back() != ' ') //Aggiungo gli spazi
                    clean+=' ';
                else if (sentence[i]>='0' && sentence[i]<='9') ///Tengo conto dei numeri
                    clean +=sentence[i];
            if (!clean.empty() && clean.back() == ' ') //Elimino eventuale spazio in fondo
                clean.pop_back();
        }
        cleaned_lines[j]=std::move(clean);
        ///Questo if serve a testare solo determinate frasi
    }
    ///Ciclo che conta gli unigrams, i bigrams e i trigrams di caratteri
    auto t1 = Clock::now();
    auto elaborate_time=chrono::duration_cast<chrono::milliseconds>(t1-t0);
    cout<<"tempo normalizzazione dataset sequenziale: "<<elaborate_time<<endl;
    t0=std::chrono::steady_clock::now();
    for (int i=0;i<cleaned_lines.size();++i)
    {
        const string& temp=cleaned_lines[i];
        for (int j=0;j<temp.length();++j)
        {
            unigrams_char[temp.substr(j,1)]++;
            if (j+1<temp.length())
                bigrams_char[temp.substr(j,2)]++;
            if (j+2<temp.length())
                trigrams_char[temp.substr(j,3)]++;
        }
    }
    t1=std::chrono::steady_clock::now();
    elaborate_time=chrono::duration_cast<chrono::milliseconds>(t1-t0);
    cout<<"tempo per ricavare unigrams,bigrams e trigrams di caratteri: "<<elaborate_time<<endl;
    t0=std::chrono::steady_clock::now();
    for (size_t j=0;j<cleaned_lines.size();++j){
        int wordCount=0;
        prev1.clear();
        prev2.clear();
        word.clear();
        const string& temp=cleaned_lines[j];
        ///Ciclo che conta gli unigrams, i bigrams e i trigrams di parole
        for (int i=0;i<=temp.length();++i)
        {
            if (i==temp.length()||temp[i]==' '){
                if (!word.empty()){
                    wordCount++;
                    unigrams_word[word]++;
                    if (wordCount>=2)
                    {
                        bigram_string=prev1;
                        bigram_string+=' ';
                        bigram_string+=word;
                        bigrams_word[bigram_string]++;
                    }
                    if (wordCount>=3)
                    {
                        trigrams_string=prev2;
                        trigrams_string+=' ';
                        trigrams_string+=prev1;
                        trigrams_string+=' ';
                        trigrams_string+=word;
                        trigrams_word[trigrams_string]++;
                    }
                    prev2=prev1;
                    prev1=word;
                    word.clear();
                }
            }else if(temp[i]!=' '){
                word+=temp[i];
            }
        }
    }
    t1 = std::chrono::steady_clock::now();
    elaborate_time=chrono::duration_cast<chrono::milliseconds>(t1-t0);
    cout<<"tempo per ricavare unigrams, bigrams e trigrams di parole: "<<elaborate_time<<endl;
    vector<pair<string,double>> bigrams_char_vector(bigrams_char.size());
    vector<pair<string,int>> bigram_counts_char(bigrams_char.begin(),bigrams_char.end());
    vector<pair<string,double>> trigrams_char_vector(trigrams_char.size());
    vector<pair<string,int>> trigram_counts_char(trigrams_char.begin(),trigrams_char.end());
    vector<pair<string,double>> bigrams_word_vector(bigrams_word.size());
    vector<pair<string,int>> bigram_counts_words(bigrams_word.begin(),bigrams_word.end());
    vector<pair<string,double>> trigrams_word_vector(trigrams_word.size());
    vector<pair<string,int>> trigram_counts_words(trigrams_word.begin(),trigrams_word.end());
    //Stampo i vari unigrams,bigrams e trigrams di caratteri e parole con il loro numero di occorrenza
    string temp;
    size_t pos;
    t0 = std::chrono::steady_clock::now();
    ///Qui calcolo le probabilità condizionate di un carattere dato un bigram di caratteri
    for (int i=0;i<bigram_counts_char.size();++i)
    {
        string prefix;
        const string& bg=bigram_counts_char[i].first;
        int bg_count=bigram_counts_char[i].second;
        double prob=0.0;
        prefix=bg.substr(0,1);
        auto it=unigrams_char.find(prefix);
        if (it!=unigrams_char.end()&&it->second>0)
            prob=static_cast<double>(bg_count)/it->second;
        bigrams_char_vector[i]={bg,prob};
    }
    ///Qui calcolo le probabilità condizionate di un carattere dato un trigram di caratteri
    for (int i=0;i<trigram_counts_char.size();++i)
    {
        string prefix;
        const string& tg=trigram_counts_char[i].first;
        int tg_count=trigram_counts_char[i].second;
        double prob=0.0;
        prefix=tg.substr(0,2);
        auto it=bigrams_char.find(prefix);
        if (it!=bigrams_char.end()&&it->second>0)
            prob=static_cast<double>(tg_count)/it->second;
        trigrams_char_vector[i]={tg,prob};
    }
    t1 = std::chrono::steady_clock::now();
    auto elaborate_time2=chrono::duration_cast<chrono::microseconds>(t1-t0);
    cout<<"Tempo per calcolare probabilità condizionate dei bigrams e trigrams di caratteri: "<<elaborate_time2<<endl;
    t0=std::chrono::steady_clock::now();
    ///Qui calcolo le probabilità condizionate di una parola dato un bigram di parole
    for (int i=0;i<bigram_counts_words.size();++i)
    {
        string prefix;
        const string& bg=bigram_counts_words[i].first;
        int bg_count=bigram_counts_words[i].second;
        size_t pos=bg.find(' ');
        double prob=0.0;
        if (pos!=string::npos)
        {
            prefix=bg.substr(0,pos);
            auto it=unigrams_word.find(prefix);
            if (it!=unigrams_word.end()&&it->second>0)
                prob=static_cast<double>(bg_count)/it->second;
        }
        bigrams_word_vector[i]={bg,prob};
    }
    ///Calcolo le probabiltà condizionate di una parola dato un trigram di parole
    for (int i=0;i<trigram_counts_words.size();++i)
    {
        string prefix;
        const string& tg=trigram_counts_words[i].first;
        int tg_count=trigram_counts_words[i].second;
        size_t pos=tg.rfind(' ');
        double prob=0.0;
        if (pos!=string::npos)
        {
            prefix=tg.substr(0,pos);
            auto it=bigrams_word.find(prefix);
            if (it!=bigrams_word.end()&&it->second>0)
                prob=static_cast<double>(tg_count)/it->second;
        }
        trigrams_word_vector[i]={tg,prob};
    }
    t1=std::chrono::steady_clock::now();
    elaborate_time=chrono::duration_cast<chrono::milliseconds>(t1-t0);
    cout<<"Tempo per calcolare probabilità condizionate dati bigrams e trigrams di parole: "<<elaborate_time<<endl;
    string w1,w2,w3,c1,c2,c3,prefix;
    ///Stampo le prob condizionate di un carattere dato un bigram di caratteri
    cout<<"===Probabilità condizionate di un carattere dato un biagram di caratteri==="<<endl;
    int printed=0;
    for (const auto& it : bigrams_char)
    {
        cout << it.first << " -> " << it.second << endl;
        if (++printed==10) break;
    }
    printed=0;
    cout << "=== Trigrammi caratteri (primi 10) ===" << endl;
    for (const auto& it : trigrams_char)
    {
        cout << it.first << " -> " << it.second << endl;
        if (++printed==10) break;
    }
    printed=0;
    cout << "=== Bigrammi parole (primi 10) ===" << endl;
    for (const auto& it : bigrams_word)
    {
        cout << it.first << " -> " << it.second << endl;
        if (++printed==10) break;
    }
    printed=0;
    cout << "=== Trigrammi parole (primi 10) ===" << endl;
    for (const auto& it : trigrams_word)
    {
        cout << it.first << " -> " << it.second << endl;
        if (++printed==10) break;
    }
    printed=0;
    cout<<"===Probabilità condizionate di un carattere dato un biagram di caratteri==="<<endl;
    for (auto & i : bigrams_char_vector)
    {
        c1=i.first.substr(0,1);
        c2=i.first.substr(1,1);
        cout<<"p("<<c2<<"|"<<c1<<")="<<i.second<<endl;
        if (++printed==10) break;
    }
    printed=0;
    cout<<"===Probabilità condizionate di un carattere dato un trigram di caratteri==="<<endl;
    for (auto & i : trigrams_char_vector)
    {
        prefix=i.first.substr(0,2);
        c3=i.first.substr(2,1);
        cout<<"p("<<c3<<"|"<<prefix<<")="<<i.second<<endl;
        if (++printed==10) break;
    }
    printed=0;
    cout<<"===Probabilità condizionate di una parola dato un bigram di parole==="<<endl;
    for (auto & i : bigrams_word_vector)
    {
        pos=i.first.find(' ');
        w1=i.first.substr(0,pos);
        w2=i.first.substr(pos+1);
        cout<<"p("<<w2<<"|"<<w1<<")="<<i.second<<endl;
        if (++printed==10) break;
    }
    printed=0;
    cout<<"===Probabilità condizionate di una parola dato un trigram di parole==="<<endl;
    for (auto & i : trigrams_word_vector)
    {
        pos=i.first.rfind(' ');
        prefix=i.first.substr(0,pos);
        w3=i.first.substr(pos+1);
        cout<<"p("<<w3<<"|"<<prefix<<")="<<i.second<<endl;
        if (++printed==10) break;
    }
    MyFileBuf.close();
    return 0;
}
