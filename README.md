# Relatório de continuidade — Trabalho final de Grafos

## 1. Objetivo do projeto

O trabalho consiste em implementar e analisar algoritmos de segmentação de imagens baseados em grafos.

O enunciado solicita três métodos:

1. Felzenszwalb e Huttenlocher (2004);
2. Cousty et al. (2018) — segmentações hierárquicas, zonas quase planas, árvores geradoras mínimas e mapas de saliência;
3. IFT (Image Foresting Transform).

Também é necessário comparar os resultados, discutir diferenças entre imagens em escala de cinza e coloridas e analisar o que mudaria caso o grafo fosse direcionado.

O projeto está sendo desenvolvido em C++, utilizando OpenCV para manipulação de imagens.

---

## 2. Estrutura do grafo implementada

A imagem é transformada em um grafo não direcionado:

- Cada pixel corresponde a um vértice.
- Cada conexão entre pixels vizinhos corresponde a uma aresta.
- O peso da aresta representa a diferença entre os pixels.

### Vizinhanças

Foi implementado suporte a duas configurações:

```cpp
enum class Neighborhood {
    Four,
    Eight
};
```

- `Four`: considera vizinhos horizontais e verticais.
- `Eight`: também considera os vizinhos diagonais.

### Cálculo dos pesos

Para imagens em escala de cinza:

\[
w(u,v)=|I(u)-I(v)|
\]

Para imagens coloridas:

\[
w(u,v)=\sqrt{(B_u-B_v)^2+(G_u-G_v)^2+(R_u-R_v)^2}
\]

O OpenCV utiliza a ordem BGR.

### Armazenamento

A classe `Graph` possui:

```cpp
std::vector<Edge> edges;
std::vector<std::vector<Edge>> adjacencyList;
```

- `edges`: armazena cada aresta uma única vez.
- `adjacencyList`: armazena as conexões nos dois sentidos.

A estrutura `Edge` é:

```cpp
struct Edge {
    int from;
    int to;
    double weight;

    Edge(int from, int to, double weight)
        : from(from), to(to), weight(weight) {}
};
```

---

## 3. DSU — Disjoint Set Union

A estrutura DSU foi implementada e estudada detalhadamente.

Ela é utilizada para manter e unir conjuntos de vértices.

### Funcionalidades

- `find`: encontra o representante de um conjunto.
- `unite`: une dois conjuntos, caso ainda sejam diferentes.
- Compressão de caminho (*path compression*).
- União por rank (*union by rank*).
- Controle de tamanho dos componentes.

A implementação também permite registrar o histórico das uniões, recurso necessário para construir a hierarquia de Cousty.

### Histórico de fusões

A estrutura utilizada é:

```cpp
struct MergeNode {
    int left;
    int right;
    double weight;
};
```

Quando dois componentes são unidos, é criado um novo nó hierárquico.

A DSU mantém:

```cpp
std::vector<int> componentTreeNode;
std::vector<MergeNode> mergeHistory;
```

- `componentTreeNode`: associa cada raiz da DSU ao nó hierárquico que representa sua componente.
- `mergeHistory`: registra as fusões aceitas.

O novo nó é identificado por:

```cpp
int newNode = static_cast<int>(parent.size())
            + static_cast<int>(mergeHistory.size());
```

A união é registrada com:

```cpp
mergeHistory.emplace_back(
    treeNodeA,
    treeNodeB,
    weight
);
```

É importante entender que os identificadores dos nós da árvore hierárquica são diferentes dos representantes da DSU.

---

## 4. Algoritmo de Kruskal e hierarquia de Cousty

A função implementada é:

```cpp
CoustyResult Cousty::buildHierarchy(const Graph& graph) const;
```

Seu funcionamento:

1. Obtém a quantidade de vértices.
2. Copia as arestas do grafo.
3. Ordena as arestas por peso crescente.
4. Em caso de empate, utiliza `from` e `to` para desempate determinístico.
5. Cria uma DSU com histórico habilitado.
6. Percorre as arestas ordenadas.
7. Utiliza `unite()` para verificar se a aresta conecta componentes diferentes.
8. Se a união acontecer, adiciona a aresta à AGM.
9. Interrompe quando encontra `V-1` arestas.
10. Verifica se o grafo era conexo.

A AGM de um grafo conexo possui:

\[
|E_{AGM}|=V-1
\]

O resultado atual é:

```cpp
struct CoustyResult {
    int vertexCount;
    std::vector<Edge> mst;
    std::vector<MergeNode> mergeHistory;
};
```

A função retorna a AGM e o histórico das fusões.

**Estado:** essa etapa foi implementada e estudada.

---

## 5. Segmentação por limiar — Cousty

Também foi implementada:

```cpp
std::vector<int> segment(
    const CoustyResult& hierarchy,
    double lambda
) const;
```

Ela recebe a hierarquia e um valor de lambda.

O funcionamento:

1. Valida o lambda.
2. Cria uma nova DSU sem histórico.
3. Percorre as arestas da AGM.
4. Une os extremos das arestas cujo peso seja menor ou igual a lambda.
5. Para quando encontra uma aresta com peso maior que lambda.
6. Percorre os vértices e atribui um identificador para cada componente.

A condição central é:

```cpp
if (edge.weight > lambda) {
    break;
}
```

A ideia é que as arestas com peso até lambda são consideradas conectadas.

A implementação gera rótulos de segmentos utilizando um `unordered_map` para associar representantes da DSU a labels sequenciais.

**Atenção:** essa implementação produz segmentações por limiar da AGM. Ela ainda não implementa o mapa de saliência completo.

---

## 6. Árvore hierárquica e mapa de saliência

Foi estudada a representação da hierarquia como uma árvore binária.

Exemplo com quatro vértices:

```text
          6 (7)
         /     \
      4 (2)   5 (5)
      / \     / \
     0   1   2   3
```

- Os vértices originais são as folhas.
- Cada fusão gera um nó interno.
- O peso do nó interno representa o peso da aresta que provocou a fusão.
- Uma árvore completa de fusões possui `2V-1` nós.

### Conceito de saliência

A saliência entre dois vértices representa o nível em que eles passam a pertencer à mesma componente na hierarquia.

Foi estudada a propriedade:

\[
S(u,v)=peso(LCA(u,v))
\]

LCA significa *Lowest Common Ancestor*, ou menor ancestral comum.

Por exemplo:

- O pai do nó 0 é 4.
- O pai do nó 2 é 5.
- O ancestral comum de 0 e 2 é 6.
- O peso do nó 6 é 7.

Logo:

\[
S(0,2)=7
\]

### Relação com a AGM

Também foi estudada uma propriedade importante:

\[
S(u,v)=
\max_{e\in caminho_{AGM}(u,v)}peso(e)
\]

Ou seja, a saliência entre dois vértices também pode ser obtida pelo maior peso encontrado no caminho único entre eles na AGM.

A interpretação de lambda é:

**A saliência indica o menor lambda a partir do qual dois vértices passam a pertencer à mesma componente.**

Não devemos confundir isso com a soma dos pesos do caminho.

### Estado da implementação

Foi proposta a inclusão do seguinte atributo em `CoustyResult`:

```cpp
std::vector<int> hierarchyParent;
```

Ele armazenaria o pai de cada nó hierárquico.

O vetor teria tamanho:

\[
2V-1
\]

Os filhos de cada fusão poderiam ter seus pais reconstruídos percorrendo `mergeHistory`.

Exemplo:

```text
hierarchyParent = {
     4,  // pai do nó 0
     4,  // pai do nó 1
     5,  // pai do nó 2
     5,  // pai do nó 3
     6,  // pai do nó 4
     6,  // pai do nó 5
    -1   // raiz
};
```

**Importante: essa alteração foi proposta, mas ainda não foi confirmada como implementada no código.**

Também foi discutido o uso de LCA de Tarjan, mas a estratégia escolhida para investigação posterior foi utilizar a própria AGM e uma Heavy-Light Decomposition (HLD).

A HLD permitiria consultar o maior peso no caminho entre dois vértices sem percorrer individualmente todo o caminho.

Complexidade esperada por consulta:

\[
O(\log^2 V)
\]

A estrutura adicional teria custo de memória linear:

\[
O(V)
\]

**Nenhuma implementação de HLD ou de mapa de saliência foi concluída até o momento.**

---

## 7. Felzenszwalb e Huttenlocher

O método de Felzenszwalb já foi implementado utilizando DSU.

Foram trabalhados os conceitos de:

- Ordenação das arestas por peso.
- Diferença interna dos componentes.
- Critério de fusão baseado no parâmetro `k`.
- Controle do tamanho mínimo dos segmentos (`minSize`).

A ideia central é comparar o peso da aresta com os limiares internos dos componentes antes de permitir uma fusão.

Também foram realizados testes de análise da AGM em imagens coloridas e em escala de cinza.

Um dos testes registrados apresentou:

```text
lambda: 10

=== Analise AGM Colorida ===
Menor peso da AGM: 0
Maior peso da AGM: 46.3573
Arestas com peso <= lambda: 6291207
Arestas com peso > lambda: 248

=== Analise AGM Escala de Cinza ===
Menor peso da AGM: 0
Maior peso da AGM: 45.0333
```

Esses resultados são registros de um teste anterior, não necessariamente os resultados finais do projeto.

---

## 8. Escala e desempenho

Uma das imagens utilizadas possui aproximadamente:

- 6.291.456 pixels;
- 6.291.456 vértices;
- Mais de 25 milhões de arestas com vizinhança de oito.

Isso torna o consumo de memória uma preocupação importante.

Algumas decisões já tomadas:

- Evitar cópias desnecessárias de vetores grandes.
- Utilizar `std::move` quando apropriado.
- Armazenar cada aresta do grafo uma única vez em `edges`.
- Utilizar a lista de adjacência apenas quando necessário.
- Evitar consultas LCA ingênuas que percorram toda a hierarquia para cada aresta.

A construção da AGM também exige ordenar as arestas, operação de custo significativo para imagens grandes.

---

## 9. O que falta fazer

### Cousty

- [ ] Confirmar se `hierarchyParent` será implementado.
- [ ] Construir a representação da AGM como árvore auxiliar.
- [ ] Implementar a Heavy-Light Decomposition.
- [ ] Implementar a consulta do maior peso em um caminho.
- [ ] Calcular a saliência das arestas do grafo original.
- [ ] Gerar uma visualização do mapa de saliência.
- [ ] Validar os resultados em imagens pequenas antes de testar imagens grandes.

### IFT

- [ ] Estudar o funcionamento do Image Foresting Transform.
- [ ] Definir a função de custo e os marcadores/sementes.
- [ ] Implementar o algoritmo.
- [ ] Gerar e comparar segmentações.

### Análise e relatório

- [ ] Comparar os três métodos.
- [ ] Avaliar imagens em escala de cinza e coloridas.
- [ ] Discutir a influência da vizinhança.
- [ ] Analisar o comportamento para grafos direcionados.
- [ ] Preparar o relatório no formato solicitado pelo enunciado.
- [ ] Incluir imagens, parâmetros e resultados experimentais.

---

## 10. Orientação para quem vai continuar

A melhor forma de continuar é preservar o código que já funciona e avançar em etapas pequenas.

A prioridade técnica é concluir o mapa de saliência de Cousty, porque a implementação atual já possui a AGM e o histórico de fusões, mas ainda não calcula a saliência de todas as arestas.

Antes de modificar arquivos, conferir a versão atual de:

- `Cousty.hpp` e `Cousty.cpp`;
- `DSU.hpp` e `DSU.cpp`;
- `Graph.hpp` e `Graph.cpp`;
- `MergeNode.hpp`;
- `Edge.hpp`.

Não presumir que as alterações propostas durante o estudo já foram aplicadas.

**Estado geral:** grafo, DSU, Kruskal, histórico de fusões e segmentação por limiar estão implementados. O mapa de saliência completo, o IFT e a análise comparativa final ainda precisam ser concluídos.