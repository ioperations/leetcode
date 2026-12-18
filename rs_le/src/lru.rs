use proc_macro::TokenStream;
use quote::quote;
use syn::{FnArg, ItemFn, LitInt, Pat, ReturnType, parse_macro_input};

pub fn lru_cache_impl(attr: TokenStream, item: TokenStream) -> TokenStream {
    // 1. Parse the optional cache capacity.
    let cache_size = if attr.is_empty() {
        quote! { 128 }
    } else {
        let lit = parse_macro_input!(attr as LitInt);
        quote! { #lit }
    };

    let input_fn = parse_macro_input!(item as ItemFn);
    let vis = &input_fn.vis;
    let sig = &input_fn.sig;
    let body = &input_fn.block;

    // 2. Collect argument names and types so the cache key type is explicit.
    let mut key_types = Vec::new();
    let mut arg_names = Vec::new();

    for arg in &sig.inputs {
        let FnArg::Typed(pat_type) = arg else {
            continue;
        };
        let Pat::Ident(pat_ident) = &*pat_type.pat else {
            continue;
        };
        let name = &pat_ident.ident;
        let ty = &pat_type.ty;
        arg_names.push(quote! { #name.clone() });
        key_types.push(quote! { #ty });
    }

    // Default to `()` when no return type is written.
    let return_type = match &sig.output {
        ReturnType::Default => quote! { () },
        ReturnType::Type(_, ty) => quote! { #ty },
    };

    // Build the key tuple type/value, e.g. `(u32, u32)`.
    let key_tuple_type = quote! { ( #(#key_types),* ) };
    let key_tuple_val = quote! { ( #(#arg_names),* ) };

    // 3. Generate the cache: a mutex-protected map plus a LRU order queue.
    let expanded = quote! {
        #vis #sig {
            static CACHE: std::sync::OnceLock<
                std::sync::Mutex<(
                    std::collections::HashMap<#key_tuple_type, #return_type>,
                    std::collections::VecDeque<#key_tuple_type>,
                )>,
            > = std::sync::OnceLock::new();

            let cache_lock = CACHE.get_or_init(|| {
                std::sync::Mutex::new((
                    std::collections::HashMap::new(),
                    std::collections::VecDeque::new(),
                ))
            });

            let cache_key = #key_tuple_val;

            // First pass: return a cached value and move its key to the back.
            {
                let mut guard = cache_lock.lock().unwrap();
                let (map, order) = &mut *guard;
                if let Some(cached_val) = map.get(&cache_key) {
                    if let Some(pos) = order.iter().position(|k| k == &cache_key) {
                        order.remove(pos);
                    }
                    order.push_back(cache_key.clone());
                    return cached_val.clone();
                }
            }

            // Second pass: cache miss, compute the original body.
            let computed_val = (|| #body)();

            // Third pass: store the result and evict the least recently used key.
            {
                let mut guard = cache_lock.lock().unwrap();
                let (map, order) = &mut *guard;

                if map.len() >= #cache_size
                    && let Some(oldest_key) = order.pop_front()
                {
                    map.remove(&oldest_key);
                }

                map.insert(cache_key.clone(), computed_val.clone());
                order.push_back(cache_key);
            }

            computed_val
        }
    };

    expanded.into()
}
