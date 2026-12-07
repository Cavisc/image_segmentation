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

### Carregamento das imagens

`Image::load` usa `cv::IMREAD_ANYCOLOR`, que preserva o número de canais do arquivo: imagens em escala de cinza ficam com 1 canal (e o grafo usa \(|I(u)-I(v)|\)), imagens coloridas ficam em BGR.

**Correção feita:** antes era usado `cv::IMREAD_COLOR`, que convertia as imagens em cinza para 3 canais iguais. Com isso, o peso virava \(\sqrt{3}\,|I(u)-I(v)|\), e `k` e `lambda` não tinham o mesmo efeito em cor e em cinza. Resultados de cinza obtidos antes dessa correção não devem ser usados.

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

Pelo Teorema 4 do artigo, as zonas quase planas da AGM são as mesmas do grafo inteiro, então unir apenas as arestas da AGM com peso ≤ lambda produz exatamente o nível lambda da hierarquia. O mapa de saliência (seção 6) representa todos esses níveis de uma vez.

Observação: o artigo usa a condição estrita `w(u) < λ` (Eq. 1); o código usa `<=`, o que apenas desloca os níveis em um.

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

**Estado:** implementado em `Cousty::buildHierarchy`.

### Implementação do mapa de saliência

Em vez da HLD, foi adotado o algoritmo do próprio artigo (Algoritmo 1): a saliência de cada aresta `{x, y}` é o peso do LCA de `x` e `y` na árvore de fusões, que já existe (`mergeHistory` + `hierarchyParent`).

```cpp
std::vector<double> Cousty::computeSaliency(const Graph& graph, const CoustyResult& hierarchy) const;
```

- O LCA é calculado com o algoritmo **offline de Tarjan**, reaproveitando a `DSU`: custo \(O((V+E)\,\alpha(V))\), contra \(O(E \log^2 V)\) da HLD.
- A DFS na árvore de fusões é **iterativa**, porque em imagens grandes a árvore pode ter milhões de níveis.
- As consultas ficam em formato CSR (`queryStart`/`queryEdges`): cada aresta é registrada nos seus dois extremos.
- O vetor retornado tem uma saliência por aresta, na mesma ordem de `graph.getEdges()`.

Como os pesos são reais (e não postos inteiros como no artigo), a saliência é o próprio peso do LCA, sem o "−1" da Eq. (6). Assim, `saliência(u) <= λ` é exatamente a condição usada em `segment(λ)`.

Também foi adicionado `segmentByRegionCount(hierarchy, k)`, que corta a hierarquia no nível com exatamente `k` regiões (aplicando as primeiras `V − k` fusões), como na Fig. 2 do artigo.

### Visualização

`SegmentationUtils::saliencyToImage(graph, saliency)` desenha o mapa na grade de Khalimsky (Fig. 5e-f do artigo), com tamanho \((2W-1) \times (2H-1)\): pixels em posições pares, arestas horizontais/verticais entre eles e cantos com o máximo dos lados vizinhos. Fundo branco, contornos mais salientes mais escuros. A escala usa o percentil 99 das saliências (valores acima saturam em preto); com o máximo, poucas arestas muito salientes deixavam todo o resto quase branco. Arestas diagonais não têm posição na grade, então não aparecem, mas influenciam a saliência das demais.

O `main.cpp` salva o resultado em `data/output/<tipo>/cousty_<nome>_saliency.png`.

### Validação

O núcleo foi testado em 300 imagens aleatórias pequenas (até 9×9, vizinhanças 4 e 8, muitos empates de peso), verificando:

- saliência igual à força bruta (menor λ em que os extremos ficam conectados);
- anti-extensividade, \(\Psi_G(w) \le w\) (Lema 5);
- Propriedade 11: nas arestas da AGM, saliência igual ao peso;
- Teorema 1: as zonas quase planas do mapa de saliência coincidem com `segment(λ)` para todo λ;
- `segmentByRegionCount(k)` produz exatamente `k` regiões.

Também foi testada uma árvore de fusões com 300 mil níveis (DFS iterativa) e uma imagem 1500×1000 com vizinhança de 8 (≈6 milhões de arestas): saliência calculada em ≈0,3 s.

Por fim, a implementação foi conferida em imagens reais do BSDS500 (6 imagens, em cor e em cinza) contra uma implementação independente em Python das zonas quase planas, feita direto pela definição (Eq. 1–3 do artigo). Em todas, os pesos coincidiram, o Lema 5 valeu e o Teorema 1 valeu **em todos os níveis distintos** (de 111 a 17.318 níveis por imagem). Ver seção 10.

Esses testes foram executados com scripts externos e não estão versionados no repositório.

---

## 7. Felzenszwalb e Huttenlocher

O método de Felzenszwalb já foi implementado utilizando DSU.

Foram trabalhados os conceitos de:

- Ordenação das arestas por peso.
- Diferença interna dos componentes.
- Critério de fusão baseado no parâmetro `k`.
- Controle do tamanho mínimo dos segmentos (`minSize`).

A ideia central é comparar o peso da aresta com os limiares internos dos componentes antes de permitir uma fusão.

A implementação segue o artigo, com uma diferença: o artigo original suaviza a imagem com um filtro gaussiano (σ = 0,8) antes de construir o grafo, e aqui essa etapa não é feita. Isso deixa a segmentação mais sensível a ruído e explica parte da diferença para os números da literatura (seção 10).

Os parâmetros usados no `main.cpp` são `k = 300` e `minSize = 50`. O valor de `k` funciona como uma escala de tamanho de região, então precisa ser ajustado à resolução da imagem (ver seção 10).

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

Medição atual (`./ImageSegmentation gaviao tigre cavalo frutas`, cada imagem em cor e em cinza, vizinhança de 8): **≈15 s no total, com pico de ≈3 GB de RAM**, dominado pela `frutas` (3072×2048, ≈25 milhões de arestas). As imagens do BSDS (481×321) levam frações de segundo cada.

---

## 9. Como compilar e executar

Dependências: CMake ≥ 3.16, compilador C++17 e OpenCV (`core`, `imgcodecs`, `imgproc`). No macOS: `brew install cmake opencv`.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8

cd build
./ImageSegmentation gaviao tigre cavalo frutas
```

- Os nomes são passados sem extensão; sem argumentos, o programa processa `frutas`.
- O executável usa caminhos relativos (`../data/...`), então deve ser executado de dentro de `build/`.
- Cada imagem é processada nas versões colorida e em cinza:
  - entrada: `data/input/<tipo>/<nome>.png`, com `<tipo>` = `colored` ou `grayscale`;
  - saídas em `data/output/<tipo>/`:

| Arquivo | Conteúdo |
|---|---|
| `<nome>.png` | Felzenszwalb: regiões coloridas |
| `<nome>_boundaries.png` | Felzenszwalb: fronteiras em vermelho sobre a imagem |
| `cousty_<nome>.png` | Cousty no limiar `lambda`: regiões coloridas |
| `cousty_<nome>_boundaries.png` | Cousty no limiar `lambda`: fronteiras |
| `cousty_<nome>_saliency.png` | Mapa de saliência na grade de Khalimsky, (2W−1)×(2H−1) |

Os parâmetros (`k`, `minSize`, `lambda` e vizinhança) são constantes no topo de `src/main.cpp`.

### Executável da IFT

```bash
cd build
./IFTSegmentation gaviao tigre cavalo frutas
```

- O uso é o mesmo do `ImageSegmentation`: nomes sem extensão (sem argumentos, processa `frutas`), execução de dentro de `build/`, versões colorida e em cinza.
- Os parâmetros (300 sementes pedidas e vizinhança de 8) são constantes no topo de `src/main_IFT.cpp`. As sementes são posicionadas em grade regular e cada uma gera uma região; a grade arredonda linhas e colunas e gera 294 sementes nas imagens de 481×321.
- Cada imagem é segmentada com duas funções de custo: `f_max` (maior peso do caminho) e `f_sum` (soma dos pesos).
- Saídas em `data/output/<tipo>/`:

| Arquivo | Conteúdo |
|---|---|
| `ift_<nome>_max.png` | IFT com `f_max`: regiões coloridas |
| `ift_<nome>_max_boundaries.png` | IFT com `f_max`: fronteiras em vermelho sobre a imagem |
| `ift_<nome>_sum.png` | IFT com `f_sum`: regiões coloridas |
| `ift_<nome>_sum_boundaries.png` | IFT com `f_sum`: fronteiras em vermelho sobre a imagem |


---

## 10. Experimentos e resultados

### Imagens de entrada

| Nome | Origem | Tamanho | Característica |
|---|---|---|---|
| `frutas`, `paisagem`, `pato`, `sol`, `urso`, `vegetacao` | Originais do projeto | de 1920×1280 a 4361×2911 | Alta resolução |
| `gaviao` | BSDS500, val/42049 | 481×321 | Objeto sobre fundo liso |
| `tigre` | BSDS500, val/108005 | 481×321 | Textura forte |
| `cavalo` | BSDS500, val/291000 | 481×321 | Marrom sobre verde, grama texturizada |

As versões em cinza das imagens do BSDS foram geradas a partir das coloridas (PNG de 8 bits, 1 canal), para que o par seja exatamente a mesma cena.

### Execução atual (`k = 300`, `minSize = 50`, `lambda = 20`, vizinhança de 8)

| Imagem | Felzenszwalb (cor / cinza) | Cousty λ=20 (cor / cinza) | Maior peso da AGM (cor / cinza) |
|---|---|---|---|
| gavião | 163 / 160 segmentos | 2.974 / 1.237 componentes | 162,9 / 94 |
| tigre | 304 / 423 | 6.447 / 1.463 | 153,7 / 88 |
| cavalo | 322 / 471 | 29.818 / 7.315 | 189,6 / 108 |
| frutas | 6.524 / 6.755 | 3.261 / 28 | 46,4 / 26 |

Observações:

- **Zonas quase planas puras "vazam".** O Cousty com `lambda` fixo funciona bem com fundo liso (gavião: pássaro, céu e galhos separados), mas no tigre quase tudo vira uma região só, e no cavalo a grama vira milhares de fragmentos. É o efeito de encadeamento (*chaining*), o mesmo do *single linkage*: uma sequência de passos pequenos liga regiões diferentes. Por isso o artigo, na Seção 8, muda os pesos da AGM (bacias hidrográficas hierárquicas, Felzenszwalb hierárquico).
- **O mapa de saliência é informativo mesmo quando o corte por `lambda` não é.** No gavião, no tigre e na `frutas`, os contornos principais aparecem com clareza.
- **Parâmetros fixos não servem para todas as imagens.** Na `frutas` (alta resolução, cores que mudam pouco de um pixel para o vizinho), o maior peso da AGM é 46 em cor e 26 em cinza. Com `lambda = 20` sobra praticamente uma região só, e `k = 300` gera milhares de segmentos minúsculos. É preciso definir `lambda` e `k` por imagem, ou cortar a hierarquia por número de regiões com `segmentByRegionCount`.

### Benchmark no BSDS500

Os dois métodos foram avaliados nas 200 imagens de teste do BSDS500, contra as 5 segmentações humanas de cada imagem (arquivos `.mat`), em cor e em cinza. O parâmetro foi varrido (`k` de 50 a 5000, com `minSize = 20`; `lambda` de 2 a 160). ODS = melhor parâmetro fixo para todo o conjunto; OIS = melhor parâmetro por imagem.

| Método | F de borda (ODS / OIS) | Covering (ODS) | PRI (ODS) | Regiões no melhor parâmetro |
|---|---|---|---|---|
| Felzenszwalb, cor | 0,577 / 0,610 (k=1000) | 0,42 | 0,75 | ≈233 |
| Felzenszwalb, cinza | 0,573 / 0,587 | 0,38 | 0,77 | ≈145 |
| Cousty (zonas quase planas), cor | 0,566 / 0,578 (λ=13) | 0,38 | 0,77 | ≈14.800 |
| Cousty (zonas quase planas), cinza | 0,556 / 0,573 (λ=8) | 0,38 | 0,77 | ≈11.000 |

Referência aproximada para o Felzenszwalb original (Arbeláez et al., 2011): F de borda 0,61 / 0,64; Covering 0,52.

Leitura:

- O Felzenszwalb fica um pouco abaixo da literatura, o que é coerente com a falta da suavização gaussiana e com o benchmark simplificado. No Covering, o melhor valor ficou na ponta da faixa testada (k = 5000), então vale testar valores maiores.
- O Cousty fica próximo no F de borda, mas as métricas de região mostram o encadeamento: no melhor `lambda`, a imagem vira poucas regiões grandes mais milhares de regiões minúsculas. A partir de λ ≈ 40, o Covering trava em 0,291, que é o valor de "imagem inteira numa região só".
- Cor supera cinza nos dois métodos, principalmente no Covering do Felzenszwalb (0,42 contra 0,38).
- O VI (não mostrado na tabela) escolheu λ = 160 (uma região só); essa métrica favorece segmentações com poucas regiões.

Ressalvas: as métricas foram reimplementadas em Python, e não com o código oficial do BSDS em MATLAB. O F de borda não faz o pareamento um a um entre pixels de borda, o que deixa os valores um pouco otimistas. Use a tabela para comparar os métodos entre si, e não para comparar valores absolutos com artigos. O benchmark não foi afetado pelo bug de carregamento das imagens em cinza (seção 2): ele passava as imagens em cinza com 1 canal direto ao grafo, sem usar `Image::load`. Os scripts do benchmark não estão versionados no repositório.

---

## 11. O que falta fazer

### Cousty

- [x] Implementar `hierarchyParent`.
- [x] Calcular a saliência das arestas do grafo original (LCA de Tarjan, sem HLD).
- [x] Gerar uma visualização do mapa de saliência (grade de Khalimsky).
- [x] Validar os resultados em imagens pequenas antes de testar imagens grandes.
- [x] Segmentação por quantidade de regiões.
- [x] Rodar o `main.cpp` nas imagens reais e gerar os mapas de saliência.
- [x] Avaliar no BSDS500 (seção 10).
- [ ] Definir `lambda` por imagem, ou cortar por número de regiões (`segmentByRegionCount`) no `main.cpp`.
- [ ] (Opcional, Seção 8 do artigo) Re-ponderar a AGM para obter hierarquias melhores: bacias hidrográficas hierárquicas (área/profundidade) ou Felzenszwalb hierárquico.

### Felzenszwalb

- [x] Implementar o método e avaliar no BSDS500.
- [ ] Definir `k` por imagem (proporcional à resolução).
- [ ] (Opcional) Suavização gaussiana (σ = 0,8) antes de construir o grafo, como no artigo original.

### IFT

- [x] Estudar o funcionamento do Image Foresting Transform.
- [x] Definir a função de custo e os marcadores/sementes (`f_max` e `f_sum`; sementes em grade regular).
- [x] Implementar o algoritmo (`IFT.hpp/.cpp`, `SeedGenerator.hpp/.cpp`, `main_IFT.cpp`).
- [x] Gerar e comparar segmentações (`data/output/` e `data/comparison/results.png`).

### Análise e relatório

- [ ] Comparar os três métodos.
- [ ] Avaliar imagens em escala de cinza e coloridas (os dados já existem: seção 10; falta escrever a análise).
- [ ] Discutir a influência da vizinhança.
- [ ] Analisar o comportamento para grafos direcionados.
- [ ] Preparar o relatório no formato solicitado pelo enunciado.
- [ ] Incluir imagens, parâmetros e resultados experimentais.

---

## 12. Orientação para quem vai continuar

A melhor forma de continuar é preservar o código que já funciona e avançar em etapas pequenas.

O núcleo de Cousty (AGM, árvore de fusões, zonas quase planas e mapa de saliência) e a IFT (`IFT.cpp`, `SeedGenerator.cpp`, `main_IFT.cpp`) estão concluídos.

Antes de modificar arquivos, conferir a versão atual de:

- `Cousty.hpp` e `Cousty.cpp`;
- `DSU.hpp` e `DSU.cpp`;
- `Graph.hpp` e `Graph.cpp`;
- `MergeNode.hpp`;
- `Edge.hpp`;
- `Image.hpp` e `Image.cpp`;
- `SegmentationUtils.hpp` e `SegmentationUtils.cpp`;
- `main.cpp`.

Não presumir que as alterações propostas durante o estudo já foram aplicadas.

**Estado geral:** grafo, DSU, Felzenszwalb, Kruskal, árvore de fusões, segmentação por limiar e por quantidade de regiões e mapa de saliência estão implementados e avaliados no BSDS500. A IFT também está implementada (`f_max` e `f_sum`, sementes em grade regular, vizinhança de 8) e validada. Falta ajustar os parâmetros por imagem.