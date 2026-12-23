#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_G 16

static int group[MAX_G], group_size, modulus, is_addition;
static int quotient_count[MAX_G];
static int quotient_cosets[MAX_G][MAX_G][MAX_G];

static int operation(int a, int b) {
    return is_addition ? (a + b) % modulus : (a * b) % modulus;
}

static int index_of(int value) {
    for (int i = 0; i < group_size; ++i)
        if (group[i] == value) return i;
    return -1;
}

static int element_order(int value, int identity) {
    int current = identity;
    for (int order = 1; order <= group_size; ++order) {
        current = operation(current, value);
        if (current == identity) return order;
    }
    return 0;
}

static int num_width(int v) {
    int w = 1;
    while (v >= 10) { w++; v /= 10; }
    return w;
}

static void sort_set(int *a, int n) {
    for (int i = 1; i < n; ++i) {
        int t = a[i], j = i - 1;
        while (j >= 0 && a[j] > t) { a[j + 1] = a[j]; --j; }
        a[j + 1] = t;
    }
}

static void print_set(const int *set, int count) {
    printf("{");
    for (int i = 0; i < count; ++i)
        printf("%s%d", i ? ", " : "", set[i]);
    printf("}");
}

/* Таблица Кэли для множества set (подгруппа или вся группа) */
static void print_cayley(const int *set, int n) {
    int w = 1;
    for (int i = 0; i < n; ++i) {
        int d = num_width(set[i]);
        if (d > w) w = d;
    }
    printf("  %*c |", w, is_addition ? '+' : '*');
    for (int j = 0; j < n; ++j) printf(" %*d", w, set[j]);
    printf("\n  ");
    for (int k = 0; k < w; ++k) putchar('-');
    printf("-+");
    for (int j = 0; j < n; ++j)
        for (int k = 0; k < w + 1; ++k) putchar('-');
    putchar('\n');
    for (int i = 0; i < n; ++i) {
        printf("  %*d |", w, set[i]);
        for (int j = 0; j < n; ++j)
            printf(" %*d", w, operation(set[i], set[j]));
        putchar('\n');
    }
}

static void write_next_permutations(FILE *output, const int *permutation, int n) {
    int current[101];
    for (int i = 1; i <= n; ++i) current[i] = permutation[i];

    do {
        for (int i = 1; i <= n; ++i) {
            if (n < 10) fprintf(output, "%d", current[i]);
            else fprintf(output, "%s%d", i == 1 ? "" : " ", current[i]);
        }
        fputc('\n', output);

        int pivot = n - 1;
        while (pivot >= 1 && current[pivot] >= current[pivot + 1]) --pivot;
        if (pivot == 0) break;

        int successor = n;
        while (current[successor] <= current[pivot]) --successor;
        int temp = current[pivot];
        current[pivot] = current[successor];
        current[successor] = temp;

        for (int left = pivot + 1, right = n; left < right; ++left, --right) {
            temp = current[left];
            current[left] = current[right];
            current[right] = temp;
        }
    } while (1);
}

static void solve_permutation(FILE *input, FILE *permutation_output) {
    int n, p[101], visited[101] = {0}, cycle_lengths[101], cycle_count = 0;
    long long inversions = 0, transpositions = 0, order = 1;
    if (fscanf(input, "%d", &n) != 1 || n < 1 || n > 100) {
        fprintf(stderr, "Invalid permutation size\n");
        exit(1);
    }
    int seen[101] = {0};
    for (int i = 1; i <= n; ++i) {
        if (fscanf(input, "%d", &p[i]) != 1 || p[i] < 1 || p[i] > n || seen[p[i]]) {
            fprintf(stderr, "Invalid permutation\n");
            exit(1);
        }
        seen[p[i]] = 1;
        for (int j = 1; j < i; ++j)
            if (p[j] > p[i]) ++inversions;
    }
    if (permutation_output) write_next_permutations(permutation_output, p, n);
    printf("Permutation (second row):");
    for (int i = 1; i <= n; ++i) printf(" %d", p[i]);
    printf("\nCycles:");
    for (int i = 1; i <= n; ++i) {
        if (visited[i]) continue;
        int v = i, length = 0;
        printf(" (");
        do {
            printf("%s%d", length ? " " : "", v);
            visited[v] = 1;
            ++length;
            v = p[v];
        } while (v != i);
        printf(")");
        cycle_lengths[cycle_count++] = length;
        transpositions += length - 1;   /* цикл длины k = k-1 транспозиций */
    }
    for (int i = 0; i < cycle_count; ++i) {
        int a = (int)order, b = cycle_lengths[i];
        while (b) { int r = a % b; a = b; b = r; }
        order = order / a * cycle_lengths[i];
    }
    printf("\nOrder (lcm of cycle lengths): %lld\n", order);
    printf("Transpositions in decomposition: %lld -> %s\n",
           transpositions, transpositions % 2 ? "odd" : "even");
    printf("Inversions: %lld -> %s\n",
           inversions, inversions % 2 ? "odd" : "even");
    printf("Parity: %s (both methods %s)\n",
           inversions % 2 ? "odd" : "even",
           (inversions % 2) == (transpositions % 2) ? "agree" : "DISAGREE");
}

static int subgroup_sets[MAX_G][MAX_G], subgroup_sizes[MAX_G], subgroup_count;

static void add_subgroup(int generator, int identity) {
    int set[MAX_G], count = 0, current = identity;
    do {
        int present = 0;
        for (int i = 0; i < count; ++i) if (set[i] == current) present = 1;
        if (present) break;
        set[count++] = current;
        current = operation(current, generator);
    } while (count < MAX_G);
    sort_set(set, count);
    for (int i = 0; i < subgroup_count; ++i) {
        if (subgroup_sizes[i] != count) continue;
        int same = 1;
        for (int j = 0; j < count; ++j)
            if (set[j] != subgroup_sets[i][j]) same = 0;
        if (same) return;
    }
    for (int i = 0; i < count; ++i) subgroup_sets[subgroup_count][i] = set[i];
    subgroup_sizes[subgroup_count++] = count;
}

/* подгруппы по возрастанию порядка */
static void sort_subgroups(void) {
    for (int i = 0; i < subgroup_count; ++i)
        for (int j = i + 1; j < subgroup_count; ++j)
            if (subgroup_sizes[j] < subgroup_sizes[i]) {
                int t = subgroup_sizes[i];
                subgroup_sizes[i] = subgroup_sizes[j];
                subgroup_sizes[j] = t;
                for (int k = 0; k < MAX_G; ++k) {
                    t = subgroup_sets[i][k];
                    subgroup_sets[i][k] = subgroup_sets[j][k];
                    subgroup_sets[j][k] = t;
                }
            }
}

static void solve_group(FILE *input) {
    char operation_name[8];
    int count, identity = -1, cyclic = 0;
    if (fscanf(input, "%7s%d%d", operation_name, &modulus, &count) != 3 ||
        modulus < 1 || count < 1 || count >= MAX_G) {
        fprintf(stderr, "Invalid group description\n");
        exit(1);
    }
    is_addition = operation_name[0] == 'A' || operation_name[0] == 'a';
    if (!is_addition && operation_name[0] != 'M' && operation_name[0] != 'm') {
        fprintf(stderr, "Operation must be ADD or MUL\n");
        exit(1);
    }
    group_size = count;
    for (int i = 0; i < count; ++i)
        if (fscanf(input, "%d", &group[i]) != 1) {
            fprintf(stderr, "Missing group element\n");
            exit(1);
        }
    for (int i = 0; i < count; ++i)
        for (int j = 0; j < count; ++j)
            if (index_of(operation(group[i], group[j])) < 0) {
                fprintf(stderr, "Input set is not closed under the operation\n");
                exit(1);
            }
    for (int i = 0; i < count; ++i) {
        int valid = 1;
        for (int j = 0; j < count; ++j)
            if (operation(group[i], group[j]) != group[j] ||
                operation(group[j], group[i]) != group[j]) valid = 0;
        if (valid) { identity = group[i]; break; }
    }
    if (identity < 0) {
        fprintf(stderr, "Input set has no identity element\n");
        exit(1);
    }

    printf("Group: (%s mod %d), %d elements\n",
           is_addition ? "addition" : "multiplication", modulus, count);
    printf("Identity element: %d\n\n", identity);

    printf("Element | Order | Inverse\n");
    printf("--------+-------+--------\n");
    int generators[MAX_G], generator_count = 0;
    for (int i = 0; i < count; ++i) {
        int order = element_order(group[i], identity);
        int inverse = -1;
        for (int j = 0; j < count; ++j)
            if (operation(group[i], group[j]) == identity) {
                inverse = group[j];
                break;
            }
        if (inverse < 0) {
            fprintf(stderr, "Input set contains a non-invertible element\n");
            exit(1);
        }
        printf("%7d | %5d | %7d\n", group[i], order, inverse);
        if (order == count) { cyclic = 1; generators[generator_count++] = group[i]; }
    }
    printf("\nCyclic: %s", cyclic ? "YES, generators of G: " : "NO");
    if (cyclic) print_set(generators, generator_count);
    printf("\n\nCayley table of G:\n");
    print_cayley(group, count);

    subgroup_count = 0;
    for (int i = 0; i < count; ++i) add_subgroup(group[i], identity);
    sort_subgroups();

    printf("\nSubgroups, generators and left cosets:\n");
    for (int i = 0; i < subgroup_count; ++i) {
        int generated_by[MAX_G], gens = 0;
        for (int g = 0; g < count; ++g) {
            int generated[MAX_G], size = 0, x = identity;
            do {
                generated[size++] = x;
                x = operation(x, group[g]);
            } while (x != identity && size < MAX_G);
            if (size != subgroup_sizes[i]) continue;
            int same = 1;
            for (int j = 0; j < size; ++j) {
                int found = 0;
                for (int k = 0; k < size; ++k)
                    if (generated[j] == subgroup_sets[i][k]) found = 1;
                if (!found) same = 0;
            }
            if (same) generated_by[gens++] = group[g];
        }
        printf("H%d = ", i + 1);
        print_set(subgroup_sets[i], subgroup_sizes[i]);
        printf(", order %d, generated by ", subgroup_sizes[i]);
        print_set(generated_by, gens);
        printf("\n    cosets:");
        int used[MAX_G] = {0};
        quotient_count[i] = 0;
        for (int g = 0; g < count; ++g) {
            int coset[MAX_G], coset_count = 0;
            for (int j = 0; j < subgroup_sizes[i]; ++j)
                coset[coset_count++] = operation(subgroup_sets[i][j], group[g]);
            sort_set(coset, coset_count);
            int all_used = 1;
            for (int j = 0; j < coset_count; ++j) {
                int index = index_of(coset[j]);
                if (index >= 0 && !used[index]) all_used = 0;
            }
            if (all_used) continue;
            for (int j = 0; j < coset_count; ++j) {
                int index = index_of(coset[j]);
                if (index >= 0) used[index] = 1;
                quotient_cosets[i][quotient_count[i]][j] = coset[j];
            }
            printf(" ");
            print_set(coset, coset_count);
            ++quotient_count[i];
        }
        putchar('\n');
    }

    int proper = 0;
    for (int i = 0; i < subgroup_count; ++i) {
        if (subgroup_sizes[i] == 1 || subgroup_sizes[i] == count) continue;
        printf("\nCayley table of H%d = ", i + 1);
        print_set(subgroup_sets[i], subgroup_sizes[i]);
        printf(":\n");
        print_cayley(subgroup_sets[i], subgroup_sizes[i]);
        proper = 1;
    }
    if (!proper)
        printf("\nNo proper non-trivial subgroups, no Cayley tables of subgroups to print.\n");

    printf("\nFactor groups G/Hk:\n");
    for (int h = 0; h < subgroup_count; ++h) {
        int q_count = quotient_count[h];
        printf("\nG/H%d: %d cosets\n  ", h + 1, q_count);
        for (int q = 0; q < q_count; ++q) {
            printf("%sC%d=", q ? "  " : "", q + 1);
            print_set(quotient_cosets[h][q], subgroup_sizes[h]);
        }
        int w = num_width(q_count) + 1;
        printf("\n  %*s |", w, "*");
        for (int q = 0; q < q_count; ++q) printf(" C%-*d", w - 1, q + 1);
        printf("\n  ");
        for (int k = 0; k < w; ++k) putchar('-');
        printf("-+");
        for (int q = 0; q < q_count; ++q)
            for (int k = 0; k < w + 1; ++k) putchar('-');
        putchar('\n');
        for (int a = 0; a < q_count; ++a) {
            printf("  C%-*d |", w - 1, a + 1);
            for (int b = 0; b < q_count; ++b) {
                int product = operation(quotient_cosets[h][a][0],
                                        quotient_cosets[h][b][0]);
                int result = -1;
                for (int q = 0; q < q_count; ++q)
                    for (int j = 0; j < subgroup_sizes[h]; ++j)
                        if (quotient_cosets[h][q][j] == product) result = q;
                printf(" C%-*d", w - 1, result + 1);
            }
            putchar('\n');
        }
    }
}

static void solve_homomorphism(FILE *input) {
    int variant;
    if (fscanf(input, "%d", &variant) != 1 || (variant != 1 && variant != 2)) {
        fprintf(stderr, "Homomorphism variant must be 1 or 2\n");
        exit(1);
    }
    int domain = variant == 1 ? 8 : 4;
    int codomain_size = 4;
    int base = 2, target_modulus = 5;
    if (variant == 2) { base = 3; target_modulus = 80; }

    int image[8], kernel[8], kernel_count = 0, image_values[8], image_count = 0;
    for (int x = 0; x < domain; ++x) {
        int value = 1;
        for (int i = 0; i < x; ++i) value = value * base % target_modulus;
        image[x] = value;
        if (value == 1) kernel[kernel_count++] = x;
        int found = 0;
        for (int j = 0; j < image_count; ++j)
            if (image_values[j] == value) found = 1;
        if (!found) image_values[image_count++] = value;
    }
    sort_set(image_values, image_count);

    int ok = 1;   /* проверка f(a + b) = f(a) * f(b) */
    for (int a = 0; a < domain; ++a)
        for (int b = 0; b < domain; ++b)
            if (image[(a + b) % domain] != image[a] * image[b] % target_modulus) ok = 0;

    int injective = kernel_count == 1;
    int surjective = image_count == codomain_size;

    printf("G  = (Z%d, + mod %d)\n", domain, domain);
    printf("G' = (%s, * mod %d)\n",
           variant == 1 ? "{1, 2, 3, 4}" : "{1, 3, 9, 27}", target_modulus);
    printf("f(x) = %d^x mod %d\n\n", base, target_modulus);
    printf("  x | f(x)\n----+-----\n");
    for (int x = 0; x < domain; ++x) printf("  %d | %d\n", x, image[x]);
    printf("\nHomomorphism check f(a+b) = f(a)*f(b) for all a, b: %s\n", ok ? "OK" : "FAILED");
    printf("Kernel: ");
    print_set(kernel, kernel_count);
    printf(", |Ker f| = %d\nImage:  ", kernel_count);
    print_set(image_values, image_count);
    printf(", |Im f| = %d\n", image_count);
    printf("|G| = |Ker f| * |Im f|: %d = %d * %d\n", domain, kernel_count, image_count);
    printf("Injective:  %s\nSurjective: %s\n", injective ? "YES" : "NO", surjective ? "YES" : "NO");
    printf("Type: %s\n",
           injective && surjective ? "isomorphism" :
           surjective ? "epimorphism (surjective, not injective)" :
           injective ? "monomorphism (injective, not surjective)" :
                       "homomorphism (neither injective nor surjective)");
}

int main(int argc, char **argv) {
    FILE *input = stdin;
    FILE *permutation_output = NULL;
    int mode;
    if (argc > 1) {
        input = fopen(argv[1], "r");
        if (!input) { perror(argv[1]); return 1; }

        const char *base = strrchr(argv[1], '/');
        const char *backslash = strrchr(argv[1], '\\');
        if (!base || (backslash && backslash > base)) base = backslash;
        base = base ? base + 1 : argv[1];
        if (strlen(base) == 10 && strncmp(base, "test", 4) == 0 &&
            base[4] >= '0' && base[4] <= '9' &&
            base[5] >= '0' && base[5] <= '9' &&
            strcmp(base + 6, ".txt") == 0) {
            char output_path[4096];
            size_t directory_length = (size_t)(base - argv[1]);
            if (directory_length + 20 >= sizeof output_path) {
                fprintf(stderr, "Input path is too long\n");
                fclose(input);
                return 1;
            }
            memcpy(output_path, argv[1], directory_length);
            snprintf(output_path + directory_length,
                     sizeof output_path - directory_length,
                     "test_%c%c_output.txt", base[4], base[5]);
            permutation_output = fopen(output_path, "w");
            if (!permutation_output) {
                perror(output_path);
                fclose(input);
                return 1;
            }
        }
    }
    if (fscanf(input, "%d", &mode) != 1) {
        fprintf(stderr, "Missing mode\n");
        return 1;
    }
    if (mode == 1) solve_permutation(input, permutation_output);
    else if (mode == 2) solve_group(input);
    else if (mode == 3) solve_homomorphism(input);
    else { fprintf(stderr, "Mode must be 1, 2, or 3\n"); return 1; }
    if (permutation_output && fclose(permutation_output) != 0) {
        perror("Could not finish permutation output file");
        if (input != stdin) fclose(input);
        return 1;
    }
    if (input != stdin) fclose(input);
    return 0;
}
